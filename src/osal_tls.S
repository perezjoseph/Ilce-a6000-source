/* Hidden shared-profile leaf for the supplied OSAL inline thread-pointer read.
 * Matches MRC p15,0,r1,c13,c0,3 at stock 0x3e5e, returning it in AAPCS r0.
 * Thread-pointer initialization and its surrounding layout remain external.
 */
.syntax unified
.arch armv7-a
.thumb
.text
.p2align 2
.global osal_route_tls
.hidden osal_route_tls
.type osal_route_tls,%function
.thumb_func
osal_route_tls:
    mrc p15, 0, r0, c13, c0, 3
    bx lr
.size osal_route_tls, .-osal_route_tls
.section .note.GNU-stack,"",%progbits
