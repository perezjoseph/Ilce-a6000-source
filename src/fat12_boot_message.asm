; Editable 16-bit x86 BIOS message program from partition 3.
; and.load/xor.load select the register-from-r/m encoding direction.
; The byte after this fragment is supplied by the proven-zero FAT boot padding.
.load_base 0x7c00
.origin 0x7c3e

start:
    push cs
    pop ds
    mov si, message
print_character:
    lodsb
    and.load al, al
    jz wait_key
    push si
    mov ah, 14
    mov bx, 7
    int 0x10
    pop si
    jmp.short print_character
wait_key:
    xor.load ah, ah
    int 0x16
    int 0x19
reboot_returned:
    jmp.short reboot_returned
message:
    .ascii "This is not a bootable disk.  Please insert a bootable floppy and\r\npress any key to try again ... \r\n"
.require_zero_after
