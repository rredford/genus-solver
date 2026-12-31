// The file browser: a card over the window with places on the left and the models of one folder on the right.
#pragma once
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <string>
#include <vector>

inline std::string decodeURI(std::string s) { // file://host/a%20b -> /a b
  if (s.rfind("file://", 0) == 0) { s = s.substr(7); size_t k = s.find('/'); s = k == std::string::npos ? "" : s.substr(k); } else return s;
  std::string o; for (size_t i = 0; i < s.size(); i++) { if (s[i] == '%' && i + 2 < s.size() && isxdigit((unsigned char)s[i + 1]) && isxdigit((unsigned char)s[i + 2])) { o += (char)std::stoi(s.substr(i + 1, 2), nullptr, 16); i += 2; } else o += s[i]; } return o; }
inline std::string lower(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
inline bool isModel(const std::string& p) { if (p.size() < 4) return false; std::string e = lower(p.substr(p.size() - 4)); return e == ".stl" || e == ".obj"; }

struct Browser {
  struct Entry { std::string name; bool dir; uintmax_t size; std::time_t when; }; struct Place { std::string name, path; };
  std::filesystem::path dir; std::string filter, error; std::vector<Entry> all, rows; std::vector<Place> places; int sel = -1, top = 0; bool newest = true;
  static std::string home() { const char* h = getenv("HOME"); return h && *h ? h : "/"; }
  void start(const std::string& from) { namespace fs = std::filesystem; std::error_code e; places.clear(); auto add = [&](const std::string& n, const std::string& p) { if (!fs::is_directory(p, e)) return; for (auto& q : places) if (q.path == p) return; places.push_back({n, p}); }; add("Started here", fs::current_path(e).string()); add("Home", home()); for (const char* n : {"Downloads", "Documents", "Desktop"}) add(n, home() + "/" + n); for (const char* m : {"/media", "/run/media", "/mnt"}) add(m, m); add("Computer", "/"); go(fs::is_directory(from, e) ? from : fs::current_path(e).string()); }
  bool go(const std::filesystem::path& to) { namespace fs = std::filesystem; std::error_code e; fs::path p = fs::absolute(to, e).lexically_normal(); if (p.has_relative_path() && !p.has_filename()) p = p.parent_path(); fs::directory_iterator it(p, fs::directory_options::skip_permission_denied, e); if (e) { error = "That folder cannot be opened."; return false; }
    error.clear(); all.clear(); const auto fileNow = fs::file_time_type::clock::now(); const auto now = std::chrono::system_clock::now(); for (; it != fs::directory_iterator(); it.increment(e)) { if (e) break; std::string n = it->path().filename().string(); if (n.empty() || n[0] == '.') continue; std::error_code q; bool d = it->is_directory(q); if (!d && !isModel(n)) continue; auto t = it->last_write_time(q); std::time_t w = q ? 0 : std::chrono::system_clock::to_time_t(now + std::chrono::duration_cast<std::chrono::system_clock::duration>(t - fileNow)); uintmax_t s = d ? 0 : it->file_size(q); all.push_back({n, d, q ? 0 : s, w}); }
    dir = p; filter.clear(); sift(); return true; }
  void up() { std::string from = dir.filename().string(); if (dir.has_parent_path() && dir != dir.parent_path() && go(dir.parent_path())) for (size_t i = 0; i < rows.size(); i++) if (rows[i].name == from) sel = (int)i; }
  void sift() { rows.clear(); std::string f = lower(filter); for (auto& x : all) if (f.empty() || lower(x.name).find(f) != std::string::npos) rows.push_back(x); std::sort(rows.begin(), rows.end(), [&](const Entry& a, const Entry& b) { if (a.dir != b.dir) return a.dir; if (newest && !a.dir && a.when != b.when) return a.when > b.when; return lower(a.name) < lower(b.name); }); sel = -1; top = 0; for (size_t i = 0; i < rows.size(); i++) if (!rows[i].dir) { sel = (int)i; break; } if (sel < 0 && !f.empty() && !rows.empty()) sel = 0; }
  // Enter: a file path to load, or "" after stepping into a folder.
  std::string enter() { namespace fs = std::filesystem; std::error_code e; std::string t = filter; if (t.rfind("file://", 0) == 0) t = decodeURI(t); if (!t.empty() && t[0] == '~') t = home() + t.substr(1); if (!t.empty() && t[0] == '/') { if (fs::is_directory(t, e)) go(t); else if (fs::exists(t, e)) return t; else error = "There is nothing at that path."; return ""; } if (sel < 0 || sel >= (int)rows.size()) return ""; auto p = dir / rows[sel].name; if (rows[sel].dir) { go(p); return ""; } return p.string(); }
  void move(int by, int fit) { if (rows.empty()) return; sel = std::max(0, std::min((int)rows.size() - 1, (sel < 0 ? (by > 0 ? -1 : 0) : sel) + by)); if (sel < top) top = sel; if (sel >= top + fit) top = sel - fit + 1; }
  void scroll(int by, int fit) { top = std::max(0, std::min((int)rows.size() - fit, top + by)); }
  static std::string sizeText(uintmax_t s) { char b[32]; if (s >= 1048576) snprintf(b, sizeof b, "%.1f MB", s / 1048576.); else snprintf(b, sizeof b, "%.0f KB", std::max(1., s / 1024.)); return b; }
  static std::string dateText(std::time_t t) { if (!t) return ""; std::tm a = *std::localtime(&t); std::time_t n = std::time(nullptr); std::tm b = *std::localtime(&n); char s[32]; bool today = a.tm_yday == b.tm_yday && a.tm_year == b.tm_year; strftime(s, sizeof s, today ? "Today %H:%M" : a.tm_year == b.tm_year ? "%d %b %H:%M" : "%d %b %Y", &a); return s; }
};
