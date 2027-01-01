/* Own DSO identity and the independently authored three-instruction leaf. */
.syntax unified
.arch armv7-a
.arm
.global _ZN11GraphicsJNI15getNativeBitmapEP7_JNIEnvP8_jobject
.type _ZN11GraphicsJNI15getNativeBitmapEP7_JNIEnvP8_jobject,%function
.global _ZNK8SkBitmap12unlockPixelsEv
.type _ZNK8SkBitmap12unlockPixelsEv,%function
.global _ZNK8SkBitmap10lockPixelsEv
.type _ZNK8SkBitmap10lockPixelsEv,%function
.global __cxa_finalize
.type __cxa_finalize,%function
.text
.balign 4
.global jnigraphics_finalize
.type jnigraphics_finalize,%function
jnigraphics_finalize:
    add r0, pc, #4
    ldr r0, [r0]
    b __cxa_finalize
    .word jnigraphics_dso_handle
.size jnigraphics_finalize, .-jnigraphics_finalize

.bss
.balign 16
.global jnigraphics_dso_handle
.type jnigraphics_dso_handle,%object
jnigraphics_dso_handle:
    .space 16
.size jnigraphics_dso_handle, .-jnigraphics_dso_handle
.section .note.GNU-stack,"",%progbits
