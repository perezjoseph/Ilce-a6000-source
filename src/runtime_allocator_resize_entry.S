/* Supplied mapped-resize entry saves incoming r3 in the stack slot later read
 * as mremap's fifth argument. Capture that otherwise scratch ABI word explicitly.
 */
.syntax unified
.arch armv7-a
.thumb
.text
.align 2
.global runtime_allocator_resize_mapped
.type runtime_allocator_resize_mapped, %function
.thumb_func
runtime_allocator_resize_mapped:
    mov r2, r3
    b.w runtime_allocator_resize_mapped_body
.size runtime_allocator_resize_mapped, .-runtime_allocator_resize_mapped
.section .note.GNU-stack,"",%progbits
