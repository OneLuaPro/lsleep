/***
lsleep
Because sometimes, you just want sleep.

@module lsleep
*/

#ifdef _WINDLL
#include <windows.h>
#define  DLL __declspec(dllexport)
#else
#include <errno.h>
#include <time.h>
#define  DLL //empty
#endif
#include <math.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

#define LSLEEP_LIBNAME "lsleep"
#define LSLEEP_VERSION "lsleep 1.0.5"

// Longest wait in seconds (about 24 days). It fits into the DWORD of Sleep()
// in milliseconds and stays away from INFINITE.
#define MAX_WAIT 2147483.0

/* Returns the time to wait in seconds. The argument counts `per_second` units
   per second. The leading table of lsleep(n) and lsleep:sleep(n) is skipped.
   Negative values and NaN do not wait. */
static double check_wait(lua_State *L, double per_second){
	int arg = lua_istable(L, 1) ? 2 : 1;
	double wait = (double) luaL_checknumber(L, arg) / per_second;
	if (wait > MAX_WAIT) return MAX_WAIT;
	if (wait > 0.0) return wait;
	return 0.0;
}

#ifndef _WINDLL
static void wait_seconds(double wait){
	struct timespec ts;
	ts.tv_sec = (time_t) wait;
	ts.tv_nsec = (long) ((wait - (double) ts.tv_sec) * 1e9);
	while (nanosleep(&ts, &ts) == -1 && errno == EINTR) {}
}
#endif

/***
Short form of `lsleep.sleep`.
@function lsleep
@param[type=number] wait The number of seconds to wait, with fractions.
@see lsleep.sleep
*/

/***
Blocks execution of your Lua script for `wait` microseconds.
Negative values do not wait. The longest wait is about 24 days.
Raises an error if `wait` is not a number.
@function usleep
@param[type=number] wait The number of microseconds to wait.
@usage lsleep.usleep(2500) -- 2.5 milliseconds
*/
static int lsleep_usleep(lua_State *L){
	double wait = check_wait(L, 1e6);
#ifdef _WINDLL
	HANDLE timer;
	LARGE_INTEGER ft;

	ft.QuadPart = -(__int64) (wait * 1e7); // 100 ns units, neg is relative

	timer = CreateWaitableTimer(NULL, TRUE, NULL);
	SetWaitableTimer(timer, &ft, 0, NULL, NULL, 0);
	WaitForSingleObject(timer, INFINITE);
	CloseHandle(timer);
#else
	wait_seconds(wait);
#endif
	return 0;
}

/***
Blocks execution of your Lua script for `wait` seconds.
On Windows the time is rounded up to whole milliseconds.
Negative values do not wait. The longest wait is about 24 days.
Raises an error if `wait` is not a number.
@function sleep
@param[type=number] wait The number of seconds to wait, with fractions.
@usage lsleep.sleep(0.05) -- 50 milliseconds
*/
static int lsleep_sleep(lua_State *L){
	double wait = check_wait(L, 1.0);
#ifdef _WINDLL
	Sleep((DWORD) ceil(wait * 1000.0));
#else
	wait_seconds(wait);
#endif
	return 0;
}

static const struct luaL_Reg lsleep_metamethods [] = {
	{"__call", lsleep_sleep},
	{NULL, NULL}

};
static const struct luaL_Reg lsleep_funcs [] = {
	{"sleep", lsleep_sleep},
	{"usleep", lsleep_usleep},
	{NULL, NULL}

};

//register table with default __call to sleep
 DLL int luaopen_lsleep(lua_State *L){
	luaL_newlib(L, lsleep_funcs); //returned table with sleep and usleep as the fields.
	luaL_newlib(L, lsleep_metamethods); //add the metatable, which adds the __call to sleep.
	lua_setmetatable(L, -2);
	lua_pushliteral(L,LSLEEP_VERSION);
	lua_setfield(L,-2,"_VERSION");
	return 1;
}

