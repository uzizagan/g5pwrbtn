/* Host-only simulation for the R6 native wrapper. Not a real SDK/ABI. */
#ifndef SMU_R6_NATIVE_MOCK
#define SMU_R6_NATIVE_MOCK
#include <stdlib.h>
typedef unsigned long ULONG;
typedef long LONG;
typedef void Object;
struct Library { unsigned lib_Version, lib_Revision; };
struct ExecBase { struct Library LibNode; };
static struct ExecBase exec_mock = {{51,68}};
static struct ExecBase *SysBase = &exec_mock;
struct Resident { const char *rt_IdString; };
struct IntuitionBase { int placeholder; };
struct Screen { int placeholder; };
static struct Screen mock_screen;
static struct Library mock_lib;
#define SYSTEMINFOTYPE_SYSTEM 1
#define SYSTEMINFOTYPE_CPUFAMILYNAME 2
#define SIGBREAKF_CTRL_C 4096ul
#define SA_MonitorObject 1ul
#define MM_EnterPowerSaveMode 0x407ul
#define MM_ExitBlanker 0x408ul
static void NewGetSystemAttrsA(char *out,size_t cap,ULONG kind,void *unused)
{
    (void)unused;
    snprintf(out,cap,"%s",kind == SYSTEMINFOTYPE_SYSTEM ?
             (getenv("MOCK_WRONG_MODEL") ? "PowerMac7,3" : "PowerMac11,2") : "G5");
}
static struct Library *OpenResource(const char *name) { (void)name; return &mock_lib; }
static struct Resident *FindResident(const char *name)
{
    static struct Resident k={"keylargo 50.17 (27.1.2022)"};
    static struct Resident s={"smu 50.4 (8.2.2023)"};
    return !strcmp(name,"keylargo.resource") ? &k : &s;
}
static ULONG SetSignal(ULONG a, ULONG b)
{
    (void)a; (void)b;
    return getenv("MOCK_CANCEL") ? SIGBREAKF_CTRL_C : 0;
}
static LONG mock_read(void *tx, unsigned char *rx)
{
    static unsigned i;
    const unsigned char values[]={0x44,0x04,0x0c,0x44};
    (void)tx;
    puts("MOCK_READ");
    if (getenv("MOCK_READ_FAIL")) return -1;
    *rx=getenv("MOCK_IDLE") ? 0x04 : values[(i<4u)? i:3u];
    ++i;
    return 1;
}
static void Delay(unsigned long ticks) { (void)ticks; }
static struct Library *OpenLibrary(const char *name, ULONG version)
{
    (void)name; (void)version;
    return getenv("MOCK_NO_INTUITION") ? NULL : &mock_lib;
}
static void CloseLibrary(struct Library *lib) { (void)lib; }
static struct Screen *LockPubScreen(const char *name)
{
    (void)name;
    return getenv("MOCK_NO_SCREEN") ? NULL : &mock_screen;
}
static void UnlockPubScreen(const char *name, struct Screen *screen)
{ (void)name; (void)screen; }
static ULONG GetAttr(ULONG tag,Object *obj,ULONG *out)
{
    (void)tag;
    if (getenv("MOCK_NO_MONITOR")) return 0;
    *out=(ULONG)(uintptr_t)obj;
    return 1;
}
static ULONG DoMethod(Object *obj,ULONG method)
{
    (void)obj;
    printf("MOCK_METHOD=0x%lx\n",method);
    return 0;
}
#endif
