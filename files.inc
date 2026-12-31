  // Part of App in main.cpp: choosing a file, and files dropped on the window.
  bool browsing = false, dropping = false, dragThumb = false; Browser br; vector<uint32_t> under; vector<Btn> bb; Box list, thumb; int bhover = -1, fit = 1, clickedRow = -1; Clock::time_point clicked;
  void browse() { br.start(set.folder); browsing = true; panel = false; under.clear(); clickedRow = -1; dirty = true; }
  void closeBrowser() { browsing = false; dragThumb = false; under.clear(); dirty = true; }
  void load(const std::string& p) { closeBrowser(); if (!isModel(p)) { say("Only STL and OBJ files can be opened."); return; } std::error_code e; set.folder = std::filesystem::absolute(p, e).parent_path().string(); set.save(); take("", p); }
  void enter() { std::string p = br.enter(); if (!p.empty()) load(p); dirty = true; }
  static std::string plain(const std::string& s) { std::string o; for (unsigned char ch : s) if (ch < 128) o += (char)ch; else if (ch >= 192) o += '?'; return o; } // the built-in lettering has no accents
  static std::string shorten(const Face& f, std::string s, int w, bool tail) { if (textWidth(f, s) <= w) return s; while (s.size() > 4 && textWidth(f, s) > w - 14) s = tail ? s.substr(1) : s.substr(0, s.size() - 1); return tail ? "..." + s : s + "..."; }
  static const int ROW = 34;

  void drawBrowser() {
    const int cw = min(860, W - 24), ch = min(620, HH - 24); card = {(W - cw) / 2, (HH - ch) / 2, cw, ch}; fillRound(c, {card.x - 1, card.y - 1, cw + 2, ch + 2}, 15, blend(BG, INK, 70)); fillRound(c, card, 14, BG);
    bb.clear(); auto add = [&](Box b, const std::string& l, int id, bool on = false, bool off = false) { bb.push_back({b, l, id, on, off}); };
    const bool wide = cw >= 640; const int lx = card.x + 24, side = wide ? 150 : 0, x = lx + side + (wide ? 18 : 0), w = card.x + cw - 24 - x, foot = card.y + ch - 60; int y = card.y + 16;
    text(c, font_title, lx, y, "Open a model", INK); y += 50; const std::string here = br.dir.string();
    if (wide) for (size_t i = 0; i < br.places.size() && y + (int)i * 40 + 34 < foot; i++) add({lx, y + (int)i * 40, side, 34}, br.places[i].name, 400 + (int)i, br.places[i].path == here);
    add({x, y, 60, 34}, "Up", 390, false, br.dir == br.dir.parent_path()); text(c, font_small, x + 74, y + (34 - font_small.line) / 2, shorten(font_small, plain(here), w - 80, true), INK); y += 42;
    std::string f = plain(br.filter); fillRound(c, {x, y, w, 36}, 9, INK); text(c, font_small, x + 14, y + (36 - font_small.line) / 2, f.empty() ? "Type to search this folder, or paste a path" : shorten(font_small, f, w - 40, true) + "|", f.empty() ? blend(INK, BG, 150) : BG); y += 44;
    int files = 0; for (auto& q : br.rows) files += !q.dir; text(c, font_small, x + 4, y + 5, files == 1 ? "1 model" : std::to_string(files) + " models", SOFT); add({x + w - 130, y, 130, 28}, br.newest ? "Newest first" : "By name", 391); y += 34;
    list = {x, y, w, foot - 8 - y}; fit = max(1, list.h / ROW); list.h = fit * ROW; const int n = (int)br.rows.size(); br.top = max(0, min(br.top, n - fit)); const bool bar = n > fit; const int rw = w - (bar ? 16 : 0); thumb = {};
    if (!n) text(c, font_small, x + 4, y + 12, br.filter.empty() ? "No STL or OBJ files or folders in here." : "Nothing in this folder matches.", SOFT);
    for (int i = 0; i < fit && br.top + i < n; i++) {
      const int k = br.top + i; auto& q = br.rows[k]; Box b{x, y + i * ROW, rw, ROW - 2}; const bool on = k == br.sel; if (on || k == bhover) fillRound(c, b, 8, on ? LIME : DEEP); const uint32_t ink = on ? DARK : INK, dim = on ? DARK : SOFT, bg = on ? LIME : k == bhover ? DEEP : BG; const int iy = b.y + 8;
      if (q.dir) { fillRound(c, {x + 10, iy, 9, 6}, 2, dim); fillRound(c, {x + 10, iy + 3, 20, 13}, 3, dim); } else { fillRound(c, {x + 12, iy, 16, 16}, 8, dim); fillRound(c, {x + 17, iy + 5, 6, 6}, 3, bg); } // a folder, or a little donut
      const int ty = b.y + (b.h - font_small.line) / 2; int right = x + rw - 12; if (!q.dir && w > 380) { std::string t = Browser::dateText(q.when), z = Browser::sizeText(q.size); text(c, font_small, right - textWidth(font_small, t), ty, t, dim); right -= 112; text(c, font_small, right - textWidth(font_small, z), ty, z, dim); right -= 84; }
      const Face& face = q.dir ? font_bold : font_small; text(c, face, x + 40, ty, shorten(face, plain(q.name), right - x - 44, false), ink); }
    if (bar) { const int h = max(30, list.h * fit / n); fillRound(c, {x + w - 8, y, 8, list.h}, 4, DEEP); thumb = {x + w - 8, y + (list.h - h) * br.top / max(1, n - fit), 8, h}; fillRound(c, thumb, 4, dragThumb ? LIME : blend(DEEP, INK, 130)); }
    text(c, font_small, lx, foot + 14, !br.error.empty() ? br.error : cw > 700 ? "You can also drop a file anywhere on the window." : "", br.error.empty() ? SOFT : INK);
    add({card.x + cw - 134, foot + 4, 110, 38}, "Open", 392, true, br.sel < 0 && br.filter.empty()); add({card.x + cw - 250, foot + 4, 110, 38}, "Cancel", 393); for (auto& b : bb) drawBtn(b, b.b.has(mx, my)); }

  void browserPress(int b, int x, int y) {
    if (b == 4 || b == 5) { br.scroll(b == 4 ? -3 : 3, fit); browserMove(x, y); return; } if (b != 1) return;
    for (auto& q : bb) if (q.b.has(x, y)) { const int id = q.id; if (q.off) return; clickedRow = -1; if (id == 390) br.up(); else if (id == 391) { br.newest = !br.newest; br.sift(); } else if (id == 392) enter(); else if (id == 393) closeBrowser(); else if (id >= 400) br.go(br.places[id - 400].path); return; }
    if (thumb.h && x >= thumb.x - 4 && x < thumb.x + 12 && y >= list.y && y < list.y + list.h) { dragThumb = true; browserMove(x, y); return; }
    if (list.has(x, y)) { const int k = br.top + (y - list.y) / ROW; if (k >= (int)br.rows.size()) return; auto t = Clock::now(); const bool twice = k == clickedRow && std::chrono::duration<double>(t - clicked).count() < .45; br.sel = k; clickedRow = k; clicked = t; if (twice) { clickedRow = -1; enter(); } } else if (!card.has(x, y)) closeBrowser(); }
  void browserMove(int x, int y) { if (dragThumb) { const int n = (int)br.rows.size(); br.top = (int)clampd(std::lround(double(y - list.y - thumb.h / 2) / max(1, list.h - thumb.h) * (n - fit)), 0, max(0, n - fit)); } const int k = list.has(x, y) && x < list.x + list.w - (thumb.h ? 16 : 0) ? br.top + (y - list.y) / ROW : -1; bhover = k < (int)br.rows.size() ? k : -1; dirty = true; }
  void browserKey(KeySym k, const char* b, int n, bool ctrl, Time when) {
    if (k == XK_Escape) closeBrowser(); else if (k == XK_Return || k == XK_KP_Enter) enter(); else if (k == XK_Up) br.move(-1, fit); else if (k == XK_Down) br.move(1, fit); else if (k == XK_Prior) br.move(-fit, fit); else if (k == XK_Next) br.move(fit, fit);
    else if (k == XK_BackSpace) { if (br.filter.empty()) { br.up(); return; } while (!br.filter.empty() && (br.filter.back() & 0xC0) == 0x80) br.filter.pop_back(); if (!br.filter.empty()) br.filter.pop_back(); br.sift(); }
    else if (ctrl && (k == XK_v || k == XK_V)) XConvertSelection(d, clip, utf8, prop, win, when); else if (!ctrl && n > 0 && (unsigned char)b[0] >= 32 && b[0] != 127) { br.error.clear(); br.filter += std::string(b, n); br.sift(); } }

  // ---- files dropped on the window (the XDND protocol) ----
  enum { kAware, kEnter, kPosition, kStatus, kLeave, kDrop, kFinished, kSel, kTypes, kCopy, kUris, kProp, DndN }; Atom dnd[DndN] = {}; Window from = 0; bool dropOk = false; int dndVersion = 5;
  void dndSetup() { const char* n[DndN] = {"XdndAware", "XdndEnter", "XdndPosition", "XdndStatus", "XdndLeave", "XdndDrop", "XdndFinished", "XdndSelection", "XdndTypeList", "XdndActionCopy", "text/uri-list", "GENUS_DROP"}; for (int i = 0; i < DndN; i++) dnd[i] = XInternAtom(d, n[i], False); Atom v5 = 5; XChangeProperty(d, win, dnd[kAware], XA_ATOM, 32, PropModeReplace, (unsigned char*)&v5, 1); XSetErrorHandler([](Display*, XErrorEvent*) { return 0; }); } // the other program may vanish in the middle of a drag
  void tell(Atom what, long a, long b, long e, long g) { XEvent m{}; auto& x = m.xclient; x.type = ClientMessage; x.window = from; x.message_type = what; x.format = 32; long l[5] = {(long)win, a, b, e, g}; for (int i = 0; i < 5; i++) x.data.l[i] = l[i]; XSendEvent(d, from, False, NoEventMask, &m); XFlush(d); }
  bool canDrop() { return dropOk && !film && !waiting; }
  void hoverDrop(bool on) { if (dropping != on) { dropping = on; under.clear(); dirty = true; } }
  std::string take(Window w, Atom p, bool erase) { std::string got; Atom t; int f; unsigned long n, left; unsigned char* data = nullptr; if (XGetWindowProperty(d, w, p, 0, 65536, erase, AnyPropertyType, &t, &f, &n, &left, &data) == Success && data) { if (f == 8) got.assign((char*)data, n); if (f == 32) got.assign((char*)data, n * sizeof(long)); XFree(data); } return got; }
  bool dndEvent(XEvent& e) {
    if (e.type == ClientMessage) { const long* l = e.xclient.data.l; const Atom t = e.xclient.message_type;
      if (t == dnd[kEnter]) { from = (Window)l[0]; dndVersion = int(l[1] >> 24 & 255); dropOk = false; for (int i = 2; i < 5; i++) dropOk |= (Atom)l[i] == dnd[kUris]; if (l[1] & 1) { std::string all = take(from, dnd[kTypes], false); for (size_t i = 0; i + sizeof(Atom) <= all.size(); i += sizeof(Atom)) { Atom a; memcpy(&a, &all[i], sizeof a); dropOk |= a == dnd[kUris]; } } return true; }
      if (t == dnd[kPosition]) { from = (Window)l[0]; hoverDrop(canDrop()); tell(dnd[kStatus], canDrop() ? 3 : 2, 0, 0, canDrop() ? (long)dnd[kCopy] : 0); return true; }
      if (t == dnd[kLeave]) { hoverDrop(false); from = 0; return true; }
      if (t == dnd[kDrop]) { from = (Window)l[0]; if (canDrop()) XConvertSelection(d, dnd[kSel], dnd[kUris], dnd[kProp], win, dndVersion >= 1 ? (Time)l[2] : CurrentTime); else { hoverDrop(false); tell(dnd[kFinished], 0, 0, 0, 0); } return true; } }
    if (e.type != SelectionNotify || e.xselection.selection != dnd[kSel]) return false;
    std::string got = e.xselection.property ? take(win, dnd[kProp], true) : ""; if (from) tell(dnd[kFinished], !got.empty(), got.empty() ? 0 : (long)dnd[kCopy], 0, 0); from = 0; hoverDrop(false); std::istringstream is(got); std::string line, model, folder; std::error_code q;
    while (std::getline(is, line)) { while (!line.empty() && strchr("\r\n ", line.back())) line.pop_back(); if (line.empty() || line[0] == '#') continue; std::string p = decodeURI(line); if (p.empty() || p[0] != '/') continue; if (std::filesystem::is_directory(p, q)) { if (folder.empty()) folder = p; } else if (isModel(p) && model.empty()) model = p; }
    typing = panel = false; if (!model.empty()) load(model); else if (!folder.empty()) { set.folder = folder; browse(); } else { closeBrowser(); say("Only STL and OBJ files can be opened."); } dirty = true; return true; }

