/* Shared-profile loader data for the alternate position-independent CRT.
 * Weak checks and calls occupy distinct writable words. The target loader
 * resolves their ordinary weak references; no host CRT is pulled into a link.
 * This defines arrays and DSO identity, not a dynamic loader or unwind runtime.
 */
typedef void (*callback)(void);
typedef void (*argument_callback)(void *);
#define HIDDEN __attribute__((visibility("hidden")))

extern void __gmon_start__(void) __attribute__((weak));
extern void __cxa_finalize(void *) __attribute__((weak));
extern void _Jv_RegisterClasses(void *) __attribute__((weak));
extern void osal_crt_register_classes(void), osal_crt_finalize_once(void);
extern int u_osal_init(void), u_osal_exit(void);

HIDDEN callback osal_crt_gmon_check = __gmon_start__;
HIDDEN callback osal_crt_gmon_call = __gmon_start__;
HIDDEN argument_callback osal_crt_finalize_check = __cxa_finalize;
HIDDEN argument_callback osal_crt_finalize_call = __cxa_finalize;
HIDDEN argument_callback osal_crt_classes_hook = _Jv_RegisterClasses;
HIDDEN void *osal_init_dso_handle = &osal_init_dso_handle;

__attribute__((section(".init_array"), used))
static callback const initializers[] = {osal_crt_register_classes, (callback)u_osal_init};
__attribute__((section(".fini_array"), used))
static callback const finalizers[] = {osal_crt_finalize_once, (callback)u_osal_exit};
