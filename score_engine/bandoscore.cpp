// bandoscore.dll (libbandoscore.dylib on macOS): the score engraving bridge of Bandoneón Studio.
// Verovio (LGPL-3.0, verovio.dll, loaded dynamically) engraves the MusicXML into SVG pages, and
// lunasvg (MIT, linked in) turns a page into RGBA pixels. It also reports where each measure sits
// on the page, so the app can draw its cursor on top.
// This file is part of Bandoneón Studio (MIT); see THIRD-PARTY-NOTICES.md.

#include <lunasvg.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdio>

extern "C" {
void *vrvToolkit_constructorResourcePath(const char *resourcePath);
void vrvToolkit_destructor(void *tkPtr);
bool vrvToolkit_loadData(void *tkPtr, const char *data);
bool vrvToolkit_loadZipDataBuffer(void *tkPtr, const unsigned char *data, int length);
bool vrvToolkit_setOptions(void *tkPtr, const char *options);
int vrvToolkit_getPageCount(void *tkPtr);
const char *vrvToolkit_renderToSVG(void *tkPtr, int page_no, bool xmlDeclaration);
void enableLog(bool value);
}

#ifdef _WIN32
#define BS_API extern "C" __declspec(dllexport)
#else
#define BS_API extern "C" __attribute__((visibility("default")))
#endif

static void *tk = nullptr;
static int pages = 0;
// first measure ordinal (0-based, document order) on each page, plus a final total.
static std::vector<int> page_first;
static std::vector<uint8_t> pixels;
static int pix_w = 0, pix_h = 0;
static std::vector<float> boxes; // per measure on the rendered page: see bs_boxes

static std::vector<std::string> measure_ids(const std::string &svg) {
    std::vector<std::string> ids;
    const std::string cls = "class=\"measure";
    size_t at = 0;
    while ((at = svg.find(cls, at)) != std::string::npos) {
        size_t open = svg.rfind('<', at);
        size_t close = svg.find('>', at);
        std::string tag = svg.substr(open, close - open);
        size_t i = tag.find(" id=\"");
        if (i != std::string::npos) {
            size_t e = tag.find('"', i + 5);
            ids.push_back(tag.substr(i + 5, e - i - 5));
        }
        at = close;
    }
    return ids;
}

// Starts Verovio with its resource folder, and gives lunasvg the Leipzig font that Verovio
// uses for music symbols inside text (the note of a metronome mark). Returns 1 when ready.
BS_API int bs_open(const char *resource_dir, const char *leipzig_ttf) {
    if (tk) return 1;
    enableLog(false);
    lunasvg_add_font_face_from_file("Leipzig", false, false, leipzig_ttf);
    tk = vrvToolkit_constructorResourcePath(resource_dir);
    return tk ? 1 : 0;
}

// Loads a score (MusicXML text, or .mxl bytes when zip is 1) and lays it out with the JSON
// options given. Returns the number of pages, 0 when Verovio cannot read it.
BS_API int bs_load(const unsigned char *data, int len, int zip, const char *options) {
    if (!tk) return 0;
    vrvToolkit_setOptions(tk, options);
    bool ok;
    if (zip) {
        ok = vrvToolkit_loadZipDataBuffer(tk, data, len);
    } else {
        std::string text((const char *)data, (size_t)len);
        ok = vrvToolkit_loadData(tk, text.c_str());
    }
    pages = ok ? vrvToolkit_getPageCount(tk) : 0;
    page_first.assign(1, 0);
    for (int p = 1; p <= pages; p++) {
        std::string svg = vrvToolkit_renderToSVG(tk, p, false);
        page_first.push_back(page_first.back() + (int)measure_ids(svg).size());
    }
    return pages;
}

// The ordinal of the first measure on page `page` (1-based); page pages+1 gives the total.
BS_API int bs_page_first(int page) {
    if (page < 1 || page > (int)page_first.size()) return -1;
    return page_first[page - 1];
}

// Renders page `page` at `width` pixels wide on white. Returns the height in pixels (0 on
// failure); the pixels and the measure boxes stay until the next call.
BS_API int bs_render(int page, int width) {
    pixels.clear(); boxes.clear(); pix_w = pix_h = 0;
    if (!tk || page < 1 || page > pages || width < 16) return 0;
    std::string svg = vrvToolkit_renderToSVG(tk, page, false);
    auto doc = lunasvg::Document::loadFromData(svg);
    if (!doc || doc->width() <= 0) return 0;
    float scale = (float)width / doc->width();
    int height = (int)(doc->height() * scale + 0.5f);
    if (height < 1 || height > 16384) return 0;
    lunasvg::Bitmap bmp = doc->renderToBitmap(width, height, 0xFFFFFFFF);
    if (bmp.isNull()) return 0;
    bmp.convertToRGBA();
    pix_w = width; pix_h = height;
    pixels.resize((size_t)width * height * 4);
    for (int y = 0; y < height; y++)
        std::memcpy(&pixels[(size_t)y * width * 4], bmp.data() + (size_t)y * bmp.stride(), (size_t)width * 4);
    // Measure boxes from the staff lines Verovio draws in each measure ("M x1 y L x2 y"), mapped
    // from its viewBox units through the page margin to pixels. (Element bounding boxes are no
    // use here: empty groups at the origin stretch them.)
    float vbw = 0.0f, mx = 0.0f, my = 0.0f;
    size_t v = svg.find("class=\"definition-scale\"");
    if (v != std::string::npos) {
        size_t b = svg.find("viewBox=\"", v);
        float x, y, w, h;
        if (b != std::string::npos && sscanf(svg.c_str() + b + 9, "%f %f %f %f", &x, &y, &w, &h) == 4) vbw = w;
    }
    size_t pm = svg.find("class=\"page-margin\" transform=\"translate(");
    if (pm != std::string::npos) sscanf(svg.c_str() + pm + 41, "%f, %f", &mx, &my);
    if (vbw <= 0.0f) return height;
    float k = doc->width() / vbw * scale;
    std::vector<size_t> starts;
    const std::string cls = "class=\"measure";
    for (size_t at = svg.find(cls); at != std::string::npos; at = svg.find(cls, at + 1)) starts.push_back(at);
    for (size_t i = 0; i < starts.size(); i++) {
        size_t end = i + 1 < starts.size() ? starts[i + 1] : svg.size();
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (size_t st = svg.find("class=\"staff\">", starts[i]); st != std::string::npos && st < end;
             st = svg.find("class=\"staff\">", st + 1)) {
            size_t q = st;
            for (int line = 0; line < 5; line++) {
                q = svg.find("<path d=\"M", q);
                if (q == std::string::npos || q >= end) break;
                float ax, ay, bx, by;
                if (sscanf(svg.c_str() + q + 10, "%f %f L%f %f", &ax, &ay, &bx, &by) == 4) {
                    x0 = std::min(x0, ax); x1 = std::max(x1, bx);
                    y0 = std::min(y0, ay); y1 = std::max(y1, ay);
                }
                q += 10;
            }
        }
        if (x1 < x0) continue;
        // Where the music of the measure starts and ends: the first and last note or rest.
        float n0 = 1e9f, n1 = -1e9f;
        for (const char *kind : {"class=\"note\"", "class=\"rest\""}) {
            for (size_t nt = svg.find(kind, starts[i]); nt != std::string::npos && nt < end; nt = svg.find(kind, nt + 1)) {
                size_t u = svg.find("translate(", svg.find("<use", nt));
                float ux, uy;
                if (u != std::string::npos && u < end && sscanf(svg.c_str() + u + 10, "%f, %f", &ux, &uy) == 2) {
                    n0 = std::min(n0, ux); n1 = std::max(n1, ux);
                }
            }
        }
        if (n1 < n0) { n0 = x0; n1 = x1; }
        boxes.push_back((float)(page_first[page - 1] + (int)i));
        boxes.push_back((x0 + mx) * k); boxes.push_back((y0 + my) * k);
        boxes.push_back((x1 + mx) * k); boxes.push_back((y1 + my) * k);
        boxes.push_back((n0 + mx) * k); boxes.push_back((n1 + mx) * k);
    }
    return height;
}

BS_API int bs_pixels(uint8_t *out, int cap) {
    if ((int)pixels.size() > cap) return 0;
    std::memcpy(out, pixels.data(), pixels.size());
    return (int)pixels.size();
}

// Copies up to `cap` floats of measure boxes, 7 per measure: ordinal, x0, y0, x1, y1 of the
// staff lines, then the x of its first and last note. Returns how many measures.
BS_API int bs_boxes(float *out, int cap) {
    int n = (int)boxes.size() < cap ? (int)boxes.size() : cap;
    std::memcpy(out, boxes.data(), n * sizeof(float));
    return n / 7;
}

BS_API void bs_close() {
    if (tk) vrvToolkit_destructor(tk);
    tk = nullptr;
}
