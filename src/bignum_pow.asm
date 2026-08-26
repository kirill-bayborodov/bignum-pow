; @file bignum_pow.asm
; @brief Independent System V AMD64 implementation of exact bignum_pow.
; @details rdi=const bignum_t *base, rsi=uint64_t exponent, rdx=bignum_t *result,
; rax=bignum_pow_status_t. The routine copies and normalizes the base before
; arithmetic, then uses exponentiation by squaring with three private records on
; the stack. mul_fixed performs bounded schoolbook products and reports overflow
; before the public destination is touched.
; ABI: rbp/rbx/r12-r15 are preserved by the public routine and by mul_fixed;
; rsp is restored on every return. No C helper, global mutable state, or external
; call is used. Errors leave result byte-for-byte unchanged.

%define CAPACITY        32
%define RECORD_QWORDS   33
%define LEN_OFFSET      256
%define RECORD_BYTES    264
%define ACC_OFF         0
%define FACTOR_OFF      RECORD_BYTES
%define TEMP_OFF        (RECORD_BYTES * 2)
%define FRAME_BYTES     (RECORD_BYTES * 3)
%define SUCCESS         0
%define ERROR_NULL     -1
%define ERROR_LENGTH   -2
%define ERROR_OVERFLOW  -3

section .text
global bignum_pow

bignum_pow:
    test    rdi, rdi
    jz      .error_null
    test    rdx, rdx
    jz      .error_null
    cmp     qword [rdi + LEN_OFFSET], CAPACITY
    ja      .error_length

    push    rbp
    mov     rbp, rsp
    push    rbx
    push    r12
    push    r13
    push    r14
    push    r15
    sub     rsp, FRAME_BYTES
    mov     r12, rdi                    ; original base pointer
    mov     r13, rdx                    ; result pointer
    mov     r14, rsi                    ; remaining exponent
    lea     r15, [rsp + TEMP_OFF]

    ; Copy and canonicalize the input into a private factor record.
    lea     rdi, [rsp + FACTOR_OFF]
    mov     rsi, r12
    mov     ecx, RECORD_QWORDS
    rep     movsq
    mov     rcx, [rsp + FACTOR_OFF + LEN_OFFSET]
    cmp     rcx, CAPACITY
    jbe     .factor_length_valid
    mov     eax, ERROR_LENGTH
    jmp     .cleanup
.factor_length_valid:
    test    rcx, rcx
    jz      .factor_cleared
.factor_trim:
    cmp     qword [rsp + FACTOR_OFF + rcx*8 - 8], 0
    jne     .factor_trim_done
    dec     rcx
    jnz     .factor_trim
.factor_trim_done:
.factor_cleared:
    mov     [rsp + FACTOR_OFF + LEN_OFFSET], rcx
    ; Clear copied words above normalized length before any direct publication.
    mov     rax, rcx
    lea     rdi, [rsp + FACTOR_OFF + rax*8]
    mov     r9, CAPACITY
    sub     r9, rax
    xor     eax, eax
    mov     rcx, r9
    rep     stosq

    ; Initialize accumulator to one; exponent zero returns this record.
    lea     rdi, [rsp + ACC_OFF]
    mov     ecx, RECORD_QWORDS
    xor     eax, eax
    rep     stosq
    mov     qword [rsp + ACC_OFF], 1
    mov     qword [rsp + ACC_OFF + LEN_OFFSET], 1
    test    r14, r14
    jz      .publish_success
    cmp     r14, 1
    je      .publish_factor_success
    cmp     qword [rsp + FACTOR_OFF + LEN_OFFSET], 0
    jne     .power_loop
    ; Zero to a positive exponent is exactly zero.
    mov     qword [rsp + ACC_OFF], 0
    mov     qword [rsp + ACC_OFF + LEN_OFFSET], 0

.power_loop:
    test    r14b, 1
    jz      .skip_multiply
    lea     rdi, [rsp + ACC_OFF]
    lea     rsi, [rsp + FACTOR_OFF]
    mov     rdx, r15
    call    mul_fixed
    test    eax, eax
    jnz     .cleanup
    lea     rdi, [rsp + ACC_OFF]
    mov     rsi, r15
    mov     ecx, RECORD_QWORDS
    rep     movsq
.skip_multiply:
    shr     r14, 1
    jz      .publish_success
    lea     rdi, [rsp + FACTOR_OFF]
    mov     rsi, rdi
    mov     rdx, r15
    call    mul_fixed
    test    eax, eax
    jnz     .cleanup
    lea     rdi, [rsp + FACTOR_OFF]
    mov     rsi, r15
    mov     ecx, RECORD_QWORDS
    rep     movsq
    jmp     .power_loop

.publish_factor_success:
    lea     rsi, [rsp + FACTOR_OFF]
    mov     rdi, r13
    mov     ecx, RECORD_QWORDS
    rep     movsq
    mov     eax, SUCCESS
    jmp     .cleanup

.publish_success:
    lea     rsi, [rsp + ACC_OFF]
    mov     rdi, r13
    mov     ecx, RECORD_QWORDS
    rep     movsq
    mov     eax, SUCCESS
.cleanup:
    add     rsp, FRAME_BYTES
    pop     r15
    pop     r14
    pop     r13
    pop     r12
    pop     rbx
    pop     rbp
    ret

.error_null:
    mov     eax, ERROR_NULL
    ret
.error_length:
    mov     eax, ERROR_LENGTH
    ret

; mul_fixed(left=rdi, right=rsi, product=rdx) -> eax status.
; All three records are canonical and have len <= CAPACITY.
mul_fixed:
    push    rbx
    push    r12
    push    r13
    push    r14
    push    r15
    mov     r12, rdi
    mov     r13, rsi
    mov     r14, rdx
    mov     rdi, r14
    mov     ecx, RECORD_QWORDS
    xor     eax, eax
    rep     stosq
    mov     r15, [r12 + LEN_OFFSET]
    mov     rbx, [r13 + LEN_OFFSET]
    xor     esi, esi                   ; i = 0
.mul_i:
    cmp     rsi, r15
    jae     .mul_done
    xor     r10d, r10d                 ; carry = 0
    xor     edi, edi                   ; j = 0
.mul_j:
    cmp     rdi, rbx
    jae     .mul_carry
    mov     rax, [r12 + rsi*8]
    mul     qword [r13 + rdi*8]        ; rdx:rax = a[i] * b[j]
    mov     rcx, rsi
    add     rcx, rdi                   ; index = i + j
    cmp     rcx, CAPACITY
    jae     .high_index
    add     rax, [r14 + rcx*8]
    adc     rdx, 0
    add     rax, r10
    adc     rdx, 0
    jc      .mul_overflow
    mov     [r14 + rcx*8], rax
    mov     r10, rdx
    inc     rdi
    jmp     .mul_j
.high_index:
    or      rdx, rdx
    jnz     .mul_overflow
    or      rax, rax
    jnz     .mul_overflow
    test    r10, r10
    jnz     .mul_overflow
    inc     rdi
    jmp     .mul_j
.mul_carry:
    test    r10, r10
    jz      .next_i
    mov     rcx, rsi
    add     rcx, rbx
    cmp     rcx, CAPACITY
    jae     .mul_overflow
    mov     rax, r10
    add     [r14 + rcx*8], rax
    xor     r10d, r10d
    adc     r10, 0
    jmp     .mul_carry
.next_i:
    inc     rsi
    jmp     .mul_i
.mul_done:
    mov     rax, [r12 + LEN_OFFSET]
    add     rax, [r13 + LEN_OFFSET]
    cmp     rax, CAPACITY
    jbe     .set_product_len
    mov     eax, CAPACITY
.set_product_len:
    mov     [r14 + LEN_OFFSET], rax
.trim_product:
    test    rax, rax
    jz      .product_zero
    cmp     qword [r14 + rax*8 - 8], 0
    jne     .product_ready
    dec     rax
    jmp     .trim_product
.product_zero:
.product_ready:
    mov     [r14 + LEN_OFFSET], rax
    xor     eax, eax
    jmp     .mul_return
.mul_overflow:
    mov     eax, ERROR_OVERFLOW
.mul_return:
    pop     r15
    pop     r14
    pop     r13
    pop     r12
    pop     rbx
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
