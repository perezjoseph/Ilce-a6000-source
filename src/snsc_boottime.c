/* Ordinary profiling writer reconstructed from the supplied p16 library.
 * External I/O and string-provider effects remain explicit call boundaries.
 */
typedef __INT32_TYPE__ s32;
typedef __UINT32_TYPE__ u32;

extern s32 snsc_boottime_open(const char *path, s32 flags);
extern u32 snsc_boottime_strlen(const char *text);
extern s32 snsc_boottime_write(s32 descriptor, const char *text, u32 count);

volatile s32 snsc_boottime_fd = -1;
const char snsc_boottime_path[] = "/proc/snsc_boot_time";

/* The original prototype is unavailable. The return preserves observed R0:
 * a failed open result, or the final write result, without interpretation.
 */
s32 write_profile(const char *text)
{
    s32 descriptor = snsc_boottime_fd;
    if (descriptor < 0) {
        descriptor = snsc_boottime_open(snsc_boottime_path, 1);
        snsc_boottime_fd = descriptor;
        if (descriptor < 0)
            return descriptor;
    }

    u32 count = snsc_boottime_strlen(text);
    /* The provider may have changed shared state; stock reloads it here. */
    return snsc_boottime_write(snsc_boottime_fd, text, count);
}
