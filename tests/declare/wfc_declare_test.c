/* A DLL for the tests of Declare (REQ-0307): stdcall routines that take and
   return Singles and Doubles among whole numbers, so that each argument is
   seen to arrive in its place on x86, x64 and ARM64. */

#include <windows.h>

/* Each argument times its own weight: a misplaced one changes the sum. */
double __stdcall WfcMixed(int a, double b, float c, int d, double e, float f,
                          int g, double h) {
    return a * 1.0 + b * 10.0 + c * 100.0 + d * 1000.0 + e * 10000.0 +
           f * 100000.0 + g * 1000000.0 + h * 10000000.0;
}

float __stdcall WfcHalf(float x) { return x / 2.0f; }

/* Twelve arguments, Doubles last, beyond every register. */
double __stdcall WfcTwelve(int a1, int a2, int a3, int a4, int a5, int a6,
                           int a7, int a8, int a9, double a10, float a11,
                           double a12) {
    return a1 + a2 * 2.0 + a3 * 3.0 + a4 * 4.0 + a5 * 5.0 + a6 * 6.0 +
           a7 * 7.0 + a8 * 8.0 + a9 * 9.0 + a10 * 10.0 + a11 * 11.0 +
           a12 * 12.0;
}

/* ByRef: the routine changes the caller's variables. */
long __stdcall WfcScale(double* x, float* y, double factor) {
    *x *= factor;
    *y = (float)(*y * factor);
    return 7;
}

/* A whole number after a Double: the stack words must stay aligned. */
long __stdcall WfcAfterDouble(double x, long n) { return (long)x * 100 + n; }

/* AddressOf: calls back a VB procedure with a ByVal and two ByRef
   arguments, and reports what it returned and what it changed. */
typedef long(__stdcall* WfcTwiceProc)(long a, long* n, double* d);
long __stdcall WfcCallBack(WfcTwiceProc procedure, long a) {
    long n = 21;
    double d = 1.25;
    const long r = procedure(a, &n, &d);
    return r * 1000000 + n * 1000 + (long)(d * 100.0);
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    (void)instance;
    (void)reason;
    (void)reserved;
    return TRUE;
}
