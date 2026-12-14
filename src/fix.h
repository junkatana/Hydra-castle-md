// Hydra Castle Labyrinth (Mega Drive) - 16.16 fixed point in place of "double". GPLv2.
#ifndef FIX_H
#define FIX_H
typedef signed short s16_;
typedef unsigned short u16_;

static inline unsigned mulu_w(u16_ a, u16_ b) { unsigned r = a; __asm__("mulu.w %1,%0" : "+d"(r) : "dmi"(b) : "cc"); return r; }
static inline int muls_w(s16_ a, s16_ b) { int r = a; __asm__("muls.w %1,%0" : "+d"(r) : "dmi"(b) : "cc"); return r; }
static inline u16_ divu_w(unsigned a, u16_ b) { __asm__("divu.w %1,%0" : "+d"(a) : "dmi"(b) : "cc"); return (u16_)a; }
static inline s16_ mods_w(int a, s16_ b) { __asm__("divs.w %1,%0\n\tswap %0" : "+d"(a) : "dmi"(b) : "cc"); return (s16_)a; }
static inline int alto(int v) { return (int)((unsigned)v << 16); }

static inline int mul_fi(int v, int i)			// 16.16 * 16-bit integer
{
	if (__builtin_constant_p(i) && (i == 0 || i == 1 || i == -1 || i == 2 || i == 3 || i == 4 || i == 8 || i == 5)) return v * i;
	s16_ k = (s16_)i;
	int r = (int)mulu_w((u16_)v, (u16_)k);
	if (k < 0) r -= alto(v);
	return r + alto(muls_w((s16_)(v >> 16), k));
}

static inline int mul_ii(int a, int b) { return muls_w((s16_)a, (s16_)b); }
int fx_mul(int a, int b);
int fx_div(int a, int b);

template<class T> struct ehint { enum { v = 0 }; };
template<> struct ehint<int> { enum { v = 1 }; };
template<> struct ehint<unsigned> { enum { v = 1 }; };
template<> struct ehint<short> { enum { v = 1 }; };
template<> struct ehint<unsigned short> { enum { v = 1 }; };
template<> struct ehint<char> { enum { v = 1 }; };
template<> struct ehint<signed char> { enum { v = 1 }; };
template<> struct ehint<unsigned char> { enum { v = 1 }; };
template<> struct ehint<long> { enum { v = 1 }; };
template<> struct ehint<unsigned long> { enum { v = 1 }; };
template<bool B, class R> struct se {};
template<class R> struct se<true, R> { typedef R t; };

struct fix {
	int v;
	fix() {}
	template<class T> constexpr fix(T i, typename se<ehint<T>::v, int>::t = 0) : v((int)((unsigned)(int)i << 16)) {}
	constexpr fix(double d) : v((int)(d * 65536.0)) {}
	static fix raw(int r) { fix f; f.v = r; return f; }
	operator int() const { return (v + ((v >> 31) & 0xFFFF)) >> 16; }	// truncates toward zero, as in C
	int floor_() const { return v >> 16; }
	fix operator-() const { return raw(-v); }
	fix& operator+=(fix o) { v += o.v; return *this; }
	fix& operator-=(fix o) { v -= o.v; return *this; }
	template<class T> fix& operator*=(T o) { *this = *this * o; return *this; }
	template<class T> fix& operator/=(T o) { *this = *this / o; return *this; }
	friend fix operator+(fix a, fix b) { return raw(a.v + b.v); }
	friend fix operator-(fix a, fix b) { return raw(a.v - b.v); }
	friend fix operator*(fix a, fix b) { return raw(fx_mul(a.v, b.v)); }
	friend fix operator/(fix a, fix b) { return raw(fx_div(a.v, b.v)); }
};
#define FOP(op) \
	template<class T> static inline typename se<ehint<T>::v, fix>::t operator op(fix a, T b) { return a op fix(b); } \
	template<class T> static inline typename se<ehint<T>::v, fix>::t operator op(T a, fix b) { return fix(a) op b; } \
	static inline __attribute__((always_inline)) fix operator op(fix a, double b) { return a op fix(b); } \
	static inline __attribute__((always_inline)) fix operator op(double a, fix b) { return fix(a) op b; }
FOP(+) FOP(-)
#undef FOP
template<class T> static inline typename se<ehint<T>::v, fix>::t operator*(fix a, T b) { return fix::raw(mul_fi(a.v, (int)b)); }
template<class T> static inline typename se<ehint<T>::v, fix>::t operator*(T b, fix a) { return fix::raw(mul_fi(a.v, (int)b)); }
static inline __attribute__((always_inline)) fix operator*(fix a, double b) { return a * fix(b); }
static inline __attribute__((always_inline)) fix operator*(double a, fix b) { return b * fix(a); }
template<class T> static inline typename se<ehint<T>::v, fix>::t operator/(fix a, T b) { return fix::raw(a.v / (int)b); }
template<class T> static inline typename se<ehint<T>::v, fix>::t operator/(T a, fix b) { return fix(a) / b; }
static inline __attribute__((always_inline)) fix operator/(fix a, double b) { return a / fix(b); }
static inline __attribute__((always_inline)) fix operator/(double a, fix b) { return fix(a) / b; }
#define FCMP(op) \
	static inline bool operator op(fix a, fix b) { return a.v op b.v; } \
	template<class T> static inline typename se<ehint<T>::v, bool>::t operator op(fix a, T b) { return a.v op ((int)b << 16); } \
	template<class T> static inline typename se<ehint<T>::v, bool>::t operator op(T a, fix b) { return ((int)a << 16) op b.v; } \
	static inline __attribute__((always_inline)) bool operator op(fix a, double b) { return a.v op fix(b).v; } \
	static inline __attribute__((always_inline)) bool operator op(double a, fix b) { return fix(a).v op b.v; }
FCMP(<) FCMP(>) FCMP(<=) FCMP(>=) FCMP(==) FCMP(!=)
#undef FCMP

static inline fix ffloor(fix a) { return fix::raw(a.v & 0xFFFF0000); }
fix sind(fix graus);
static inline fix cosd(fix g) { return sind(fix::raw(g.v + (90 << 16))); }
fix atan2d(fix y, fix x);		// degrees, -180..180
fix distf(fix a, fix b);		// sqrt(a*a + b*b)

// pointer that converts to any type, like C's void*
struct anyp {
	void* p;
	anyp() {}
	anyp(void* q) : p(q) {}
	template<class T> operator T*() const { return (T*)p; }
};
#endif
