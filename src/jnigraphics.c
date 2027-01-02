/* Independent ordinary bitmap adapters, reconstructed from the supplied ARM
 * interface. The opaque VM and bitmap providers are external to this source.
 */
typedef unsigned int u32;
typedef unsigned char u8;

extern void *jnigraphics_get_native_bitmap(void *, void *)
    __asm__("_ZN11GraphicsJNI15getNativeBitmapEP7_JNIEnvP8_jobject");
extern void jnigraphics_lock_pixels(void *)
    __asm__("_ZNK8SkBitmap10lockPixelsEv");
extern void jnigraphics_unlock_pixels(void *)
    __asm__("_ZNK8SkBitmap12unlockPixelsEv");

static u32 load_word(const void *base, u32 offset)
{
    return *(const volatile u32 *)((const u8 *)base + offset);
}

static void store_word(void *base, u32 offset, u32 value)
{
    *(volatile u32 *)((u8 *)base + offset) = value;
}

int AndroidBitmap_getInfo(void *environment, void *object, void *information)
{
    void *bitmap;
    u32 value, format;
    u8 configuration;
    if (!environment || !object)
        return -1;
    bitmap = jnigraphics_get_native_bitmap(environment, object);
    if (!bitmap)
        return -2;
    if (!information)
        return 0;

    /* Interleaving matters when information aliases the bitmap fields. */
    value = load_word(bitmap, 28);
    store_word(information, 0, value);
    value = load_word(bitmap, 32);
    store_word(information, 4, value);
    value = load_word(bitmap, 24);
    store_word(information, 16, 0);
    store_word(information, 8, value);
    configuration = *((const volatile u8 *)bitmap + 36);
    switch (configuration) {
    case 2: format = 8; break;
    case 4: format = 4; break;
    case 5: format = 7; break;
    case 6: format = 1; break;
    default: format = 0; break;
    }
    store_word(information, 12, format);
    return 0;
}

int AndroidBitmap_unlockPixels(void *environment, void *object)
{
    void *bitmap;
    if (!environment || !object)
        return -1;
    bitmap = jnigraphics_get_native_bitmap(environment, object);
    if (!bitmap)
        return -2;
    jnigraphics_unlock_pixels(bitmap);
    return 0;
}

int AndroidBitmap_lockPixels(void *environment, void *object, void *pixels_out)
{
    void *bitmap;
    u32 pixels;
    if (!environment || !object)
        return -1;
    bitmap = jnigraphics_get_native_bitmap(environment, object);
    if (!bitmap)
        return -2;
    jnigraphics_lock_pixels(bitmap);
    pixels = load_word(bitmap, 16);
    if (!pixels) {
        jnigraphics_unlock_pixels(bitmap);
        return -3;
    }
    if (pixels_out)
        store_word(pixels_out, 0, pixels);
    return 0;
}
