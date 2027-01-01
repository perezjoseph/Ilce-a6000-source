/* Deliberate entry frames for supplied diagnostic stack visibility.
 * These are ordinary AAPCS frames, not copies of firmware byte ranges.
 */
.syntax unified
.thumb
.text
.align 2
.global dump_trace
.type dump_trace, %function
.thumb_func
dump_trace:
    push.w {r4-r11, lr}
    sub sp, sp, #36
    add r1, sp, #32
    add r2, sp, #12
    bl osal_dump_trace_body
    add sp, sp, #36
    pop.w {r4-r11, pc}
.size dump_trace, .-dump_trace

.align 2
.global uipc_oom
.type uipc_oom, %function
.thumb_func
uipc_oom:
    push {r4-r7, lr}
    sub.w sp, sp, #516
    mov r1, sp
    bl osal_uipc_oom_body
    add.w sp, sp, #516
    pop {r4-r7, pc}
.size uipc_oom, .-uipc_oom
