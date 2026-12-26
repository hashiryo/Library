#pragma once
#include <algorithm>
#include "mylib/geometry/Line.hpp"
namespace geo {
// p + d * (b / a) for integer coordinates. It multiplies first, so the result is exact when it is a lattice point.
template <class K> Point<K> point_along(const Point<K>& p, const Point<K>& d, make_long_t<K> b, make_long_t<K> a) { return {K(p.x + K(__int128_t(d.x) * b / a)), K(p.y + K(__int128_t(d.y) * b / a))}; }
template <class K> struct Segment {
 using P= Point<K>;
 P p, q;
 Segment() {}
 Segment(const P& p, const P& q): p(p), q(q) {}
 // do not consider the direction
 bool operator==(const Segment& s) const { return (p == s.p && q == s.q) || (p == s.q && q == s.p); }
 bool operator!=(const Segment& s) const { return !(*this == s); }
 bool on(const P& r) const { return ccw(p, q, r) == ON_SEGMENT; }
 P& operator[](int i) { return i ? q : p; }
 const P& operator[](int i) const { return i ? q : p; }
 long double length() const { return dist(p, q); }
 P closest_point(const P& r) const {
  P d= q - p;
  if constexpr(is_integral_v<K>) {
   make_long_t<K> a= dot(r - p, d), b= norm2(d);
   return a <= 0 ? p : a >= b ? q : point_along(p, d, a, b);
  } else {
   K a= dot(r - p, d), b;
   return sgn(a) > 0 ? sgn(a - (b= norm2(d))) < 0 ? p + a / b * d : q : p;
  }
 }
 friend ostream& operator<<(ostream& os, const Segment& s) { return os << s.p << "---" << s.q; }
 friend Visualizer& operator<<(Visualizer& vis, const Segment& s) { return vis.ofs << "Segment " << s.p.x << " " << s.p.y << " " << s.q.x << " " << s.q.y << "\n", vis; }
};
// 1: properly crossing, 0: no intersect, 2: same line
template <class K> vector<Point<K>> cross_points(const Segment<K>& s, const Line<K>& l) {
 Point d= s.q - s.p;
 if constexpr(is_integral_v<K>) {  // compare without division
  make_long_t<K> a= cross(d, l.d), b= cross(l.p - s.p, l.d);
  if(a) {
   if(a < 0) a= -a, b= -b;
   if(b < 0 || b > a) return {};          // no intersect
   return {point_along(s.p, d, b, a)};  // properly crossing
  }
  if(b) return {};  // disjoint parallel
 } else {
  K a= cross(d, l.d), b= cross(l.p - s.p, l.d);
  if(sgn(a)) {
   if(b/= a; sgn(b) < 0 || sgn(b - 1) > 0) return {};  // no intersect
   else return {s.p + b * d};                          // properly crossing
  }
  if(sgn(b)) return {};  // disjoint parallel
 }
 return {s.p, s.q};  // same line
}
template <class K> vector<Point<K>> cross_points(const Line<K>& l, const Segment<K>& s) { return cross_points(s, l); }
// 2: same line, 0: no intersect, 1: ...
template <class K> vector<Point<K>> cross_points(const Segment<K>& s, const Segment<K>& t) {
 Point d= s.q - s.p, e= t.q - t.p;
 if constexpr(is_integral_v<K>) {  // compare without division
  make_long_t<K> a= cross(d, e), b= cross(t.p - s.p, e), c= cross(d, s.p - t.p);
  if(a) {
   if(a < 0) a= -a, b= -b, c= -c;
   if(b < 0 || b > a || c < 0 || c > a) return {};  // no intersect
   return {point_along(t.p, e, c, a)};              // properly crossing
  }
  if(b || c) return {};  // disjoint parallel
 } else {
  K a= cross(d, e), b= cross(t.p - s.p, e);
  if(sgn(a)) {
   if(b/= a; sgn(b) < 0 || sgn(b - 1) > 0) return {};                       // no intersect
   if(b= cross(d, s.p - t.p) / a; sgn(b) < 0 || sgn(b - 1) > 0) return {};  // no intersect
   return {t.p + b * e};                                                    // properly crossing
  }
  if(sgn(b) || (t.p == t.q && sgn(cross(d, s.p - t.p)))) return {};  // disjoint parallel. b is always 0 when t is a point
 }
 vector<Point<K>> ps;  // same line
 auto insert_if_possible= [&](const Point<K>& p) {
  for(auto q: ps)
   if(p == q) return;
  ps.emplace_back(p);
 };
 if(sgn(dot(t.p - s.p, t.q - s.p)) <= 0) insert_if_possible(s.p);
 if(sgn(dot(t.p - s.q, t.q - s.q)) <= 0) insert_if_possible(s.q);
 if(sgn(dot(s.p - t.p, s.q - t.p)) <= 0) insert_if_possible(t.p);
 if(sgn(dot(s.p - t.q, s.q - t.q)) <= 0) insert_if_possible(t.q);
 return ps;
}
enum INTERSECTION { CROSSING, TOUCHING, DISJOINT, OVERLAP };
ostream& operator<<(ostream& os, INTERSECTION i) { return os << (i == CROSSING ? "CROSSING" : i == TOUCHING ? "TOUCHING" : i == DISJOINT ? "DISJOINT" : "OVERLAP"); }
template <class K> INTERSECTION intersection(const Segment<K>& s, const Segment<K>& t) {
 auto cp= cross_points(s, t);
 if constexpr(is_integral_v<K>)
  if(cp.size() == 1) {  // cp[0] may be rounded, so look at the parameters instead
   Point d= s.q - s.p, e= t.q - t.p;
   make_long_t<K> a= cross(d, e), b= cross(t.p - s.p, e), c= cross(d, s.p - t.p);
   return !a || !b || a == b || !c || a == c ? TOUCHING : CROSSING;
  }
 return cp.size() == 0 ? DISJOINT : cp.size() == 2 ? OVERLAP : cp[0] == s.p || cp[0] == s.q || cp[0] == t.p || cp[0] == t.q ? TOUCHING : CROSSING;
}
template <class K> make_long_t<K> dist2(const Segment<K>& s, const Point<K>& p) { return dist2(p, s.closest_point(p)); }
template <class K> make_long_t<K> dist2(const Point<K>& p, const Segment<K>& s) { return dist2(s, p); }
template <class K> make_long_t<K> dist2(const Segment<K>& s, const Line<K>& l) { return cross_points(s, l).size() ? 0 : min(dist2(s.p, l), dist2(s.q, l)); }
template <class K> make_long_t<K> dist2(const Line<K>& l, const Segment<K>& s) { return dist2(s, l); }
template <class K> make_long_t<K> dist2(const Segment<K>& s, const Segment<K>& t) { return cross_points(s, t).size() ? 0 : min({dist2(s, t.p), dist2(s, t.q), dist2(t, s.p), dist2(t, s.q)}); }
template <class K> Segment<K> Affine<K>::operator()(const Segment<K>& s) { return {(*this)(s.p), (*this)(s.q)}; }
}
