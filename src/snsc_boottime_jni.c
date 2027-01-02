/* Ordinary JNI-table adapter reconstructed from the supplied partition-16 DSO.
 * The environment and input remain opaque ARM32 values; no native VM runs.
 */
typedef __UINT32_TYPE__ jni_word;
typedef __INT32_TYPE__ jni_signed;

typedef const char *(*jni_acquire)(volatile jni_word *environment,
                                  jni_word input, jni_word copy_flag);
typedef jni_word (*jni_release)(volatile jni_word *environment,
                                jni_word input, const char *characters);

extern jni_signed write_profile(const char *characters);

/* The Java declaration is unavailable. Preserve the observed raw return word
 * from the final callback; the writer's return does not control this body.
 */
jni_word Java_com_sony_jp_snscboottime_SnscBootTime_nativeWriteProfile(
    volatile jni_word *environment, jni_word unused, jni_word input)
{
    (void)unused;
    const volatile jni_word *table = (const volatile jni_word *)*environment;
    jni_acquire acquire = (jni_acquire)table[0x2a4 / sizeof(jni_word)];
    const char *characters = acquire(environment, input, 0);

    (void)write_profile(characters);

    /* A provider may replace the environment table during either call. */
    table = (const volatile jni_word *)*environment;
    jni_release release = (jni_release)table[0x2a8 / sizeof(jni_word)];
    return release(environment, input, characters);
}
