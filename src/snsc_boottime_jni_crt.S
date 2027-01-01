/* Separate supplied JNI DSO finalizer and its own zero-initialized identity. */
.syntax unified
.arch armv7-a
.arm
.text
.balign 4
.global snsc_boottime_jni_finalize
.type snsc_boottime_jni_finalize,%function
snsc_boottime_jni_finalize:
    add r0, pc, #4
    ldr r0, [r0]
    b __cxa_finalize
    .word snsc_boottime_jni_dso_handle
.size snsc_boottime_jni_finalize, .-snsc_boottime_jni_finalize

/* A separate section lets the offline joined target retain the two DSOs'
 * independent mapping boundaries when it exercises descriptor-page faults. */
.section .snsc_boottime_jni_bss,"aw",%nobits
.balign 16
.global snsc_boottime_jni_dso_handle
.type snsc_boottime_jni_dso_handle,%object
snsc_boottime_jni_dso_handle:
    .space 16
.size snsc_boottime_jni_dso_handle, .-snsc_boottime_jni_dso_handle
.section .note.GNU-stack,"",%progbits
