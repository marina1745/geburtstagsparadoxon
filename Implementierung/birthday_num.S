.intel_syntax noprefix
.global birthday_num_asm
.global sqrt_asm
.global sqrt_asm_heron
.global log_asm
.global log_asm
.global log_asm_taylor
.global log_asm_simd
.global log_asm_simd_5iter
.global count_number_digits_before_comma
.global sqrt_digit_by_digit
.global birthday_num_asm_sqrtss


.section .rodata
.LC0: .int 0x3f800000 // representation of 1 as float
.LC1: .int 0x3f000000 // representation of 0.5 as float
.LC2: .int 0x007fffff // mask for the lowest 23 bits only (= mantissa of a float)
.LC3: .int 0x3f800000 // mask that depicts the value 127 in the exponent of a float, while mantissa stays 0
.LC4: .int 0x41000000 // representation of 8 as float 
/*
 * LC5 - LC7 are constants used for calculations with simd
 * LC5: the numbers -2, 3, -4, 5 depicted as floats
 * LC6: the numbers -1/2, 1/3, -1/4, 1/5 depicted as floats
 * LC7: the numbers -4, 4, -4, 4 as floats
 */
.LC5: .int 0x40a00000,0xc0800000,0x40400000,0xc0000000
.LC6: .int 0x3e4ccccd,0xbe800000,0x3ea8f5c3,0xbf000000
.LC7: .int 0x40800000,0xc0800000,0x40800000,0xc0800000
.LC8: .string "%f\n" //debug Strings
.LC9: .string "%lu\n"
.LC10: .quad 0xfffffffffffffffe //mask that ignores the least significant bit
.LC11: .quad 0x0000000000000003 //mask that ignores everything but the two least significant bits

.LC12: .quad 0x8000000000000000 // most significant bit of 64 bit
.LC13: .int 0x5f000000 //2^63 as float


.text

/*
 * Function:     birthday_num_asm
 * Purpose:      calculates the needed people k for given probability p and number of days n based on the formula of
 *               the birthday problem, a well-known problem in theoretical computer science
 * Parameters:   unsigned long n: number of days n   (expected in rdi)
 *               float p: probability p              (expected in xmm0)
 * Returns:      float k: the people needed for the given probability p and days n
 */
birthday_num_asm:

    //xmm0: 1-p
    movss xmm1, dword ptr [rip + .LC0]
    subss xmm1, xmm0
    movss xmm0, xmm1

    //xmm0: ln(x)
    push rdi
    call log_asm
    pop rdi

    //xmm1: 8*n*x
    //a shift left before converting would be faster, but limits the max of n
    //special handling if sign bit is set
    test rdi, rdi
    js .Lsign_bit_set
    cvtsi2ss xmm1, rdi
    jmp .Lcontinue_after_conversion

    .Lsign_bit_set:
    //as there is only a SSE Operation where a signed 64 bit long gets converted to a float 
    //the input value gets divided by 2, converted and added onto itself to multiply by 2
    //the lost bit in odd values can be neglected due to floats cannot represet every integral value in this range 
    shr rdi, 1
    cvtsi2ss xmm1, rdi
    addss xmm1, xmm1

    .Lcontinue_after_conversion:
    mulss xmm1, xmm0
    mulss xmm1, dword ptr [rip + .LC4]

    //xmm0: 1-x
    movss xmm0, dword ptr [rip + .LC0]
    subss xmm0, xmm1

    //xmm0: sqrt(x) 
    sub rdi,8
    call sqrt_asm
    add rdi, 8

    //xmm0: (1+x)*0.5
    addss xmm0, dword ptr [rip + .LC0]
    mulss xmm0, dword ptr [rip + .LC1]
    ret

/*
 * Function:     birthday_num_asm_sqrtss
 * Purpose:      calculates the needed people k for given probability p and number of days n based on the formula of
 *               the birthday problem, a well-known problem in theoretical computer science, essentially the same as
 *               birthday_num_asm, but uses sqrtss for the square root calculation
 *               We are aware of the code duplicate, but we asked our tutor in advance and he said that for performance
 *               reasons it would be acceptable
 * Parameters:   unsigned long n: number of days n   (expected in rdi)
 *               float p: probability p              (expected in xmm0)
 * Returns:      float k: the people needed for the given probability p and days n
 */
birthday_num_asm_sqrtss:

    //xmm0: 1-x 
    movss xmm1, dword ptr [rip + .LC0]
    subss xmm1, xmm0
    movss xmm0, xmm1

    //xmm0: ln(x)
    push rdi
    call log_asm
    pop rdi

    //xmm1: 8*n*x
    //a shift left before converting would be faster, but limits the max of n
    //special handling if sign bit is set
    test rdi, rdi
    js .Lsign_bit_set_sqrtss
    cvtsi2ss xmm1, rdi
    jmp .Lcontinue_after_conversion_sqrtss

    .Lsign_bit_set_sqrtss:
    //as there is only a SSE Operation where a signed 64 bit long gets converted to a float 
    //the input value gets divided by 2, converted and added onto itself to multiply by 2
    //the lost bit in odd values can be neglected due to floats cannot represet every integral value in this range 
    shr rdi, 1
    cvtsi2ss xmm1, rdi
    addss xmm1, xmm1

    .Lcontinue_after_conversion_sqrtss:
    mulss xmm1, xmm0
    mulss xmm1, dword ptr [rip + .LC4]

    //xmm0: 1-x
    movss xmm0, dword ptr [rip + .LC0]
    subss xmm0, xmm1

    //xmm1: sqrt(x)
    sqrtss xmm0, xmm0

    //xmm0: (1+x)*0.5
    addss xmm0, dword ptr [rip + .LC0]
    mulss xmm0, dword ptr [rip + .LC1]
    ret

/*
 * Function:     sqrt_asm
 * Purpose:      calculates the sqrt of a given number x by calculating the sqrt of the mantissa and exponent of a
 *               float separately and using a LUT, thereby making use IEEE 754 depiction of floats
 * Parameters:   float x: number to calculate the sqrt of   (expected in xmm0)
 * Returns:      float s: square root of number x                               
 */
sqrt_asm:    
    //xmm0: extract the exponent e
    movd eax, xmm0
    shr eax, 23
    sub al, 127

    //xmm1: retrieve sqrt(2^e) from lookup table
    lea rcx, [rip + LUT_SQRT_EXP]
    movss xmm1, dword ptr [rcx + rax * 4]

    //xmm0: change exponent of x to 127 (= 0) to get the mantissa
    movd ecx, xmm0
    and ecx, dword ptr [rip + .LC2] 
    or ecx, dword ptr [rip + .LC3]  
    movd xmm0, ecx

    //scale mantissa to fit in range of table
    subss xmm0, dword ptr [rip + .LC0]
    mulss xmm0, dword ptr [rip + LUT_SQRT_MAN_SCALE]
    cvtss2si eax, xmm0

    //xmm0: retrieve sqrt(m) from lookup table 
    lea rcx, [rip + LUT_SQRT_MAN]
    movss xmm0, dword ptr [rcx + rax * 4]

    // calculate xmm1 [sqrt(2^e)] * xmm0 [sqrt(m)]
    mulss xmm0, xmm1
    ret

/*
 * Function:     log_asm
 * Purpose:      calculates the natural logarithm of a given number x by calculating the exponent and mantissa seperatly
 *               using a lookup table
 * Parameters:   float x: number to calculate the natural logarithm of  (expected in xmm0)
 * Returns:      float s: natural logarithm of number x
 */
log_asm:
    
    //eax: extract exponent e
    movd eax, xmm0
    shr eax, 23
    
    //xmm1: retrieve e * ln(2) from lookup table 
    lea rcx, [rip + LUT_LOG_EXP]
    movss xmm1, dword ptr [rcx + rax * 4]

    //xmm0: change exponent of x to 127 (= 0) to get the mantissa 
    movd ecx, xmm0
    and ecx, dword ptr [rip + .LC2] 
    or ecx, dword ptr [rip + .LC3]  
    movd xmm0, ecx

    //scale mantissa to fit in range of table
    subss xmm0, dword ptr [rip + .LC0]
    mulss xmm0, dword ptr [rip + LUT_LOG_MAN_SCALE]
    cvtss2si rdx, xmm0

    //xmm0: retrieve ln(m) from lookup table 
    lea rcx, [rip + LUT_LOG_MAN]
    movss xmm0, dword ptr [rcx + rdx * 4]

    //calculate xmm1 [e * ln(2)] + xmm0 [ln(m)]
    addss xmm0, xmm1
    ret

/*
-------------------------------------------------------------------------------------------------------
The following functions are not used in our birthdaynum solution.
With these we compare our solution against other implementations.

Iterative functions expect a value from 1 to 255 (both inclusive) for the amount of iterations.
-------------------------------------------------------------------------------------------------------
*/

/*
 * Function:     log_asm_taylor
 * Purpose:      calculates the natural logarithm of a given number x by using the taylor series for an approximation
 * Parameters:   float x:  number to calculate the natural logarithm of    (expected in xmm0)
 *               ushort i: number of iterations                            (expected in dil)
 * Returns:      float s:  natural logarithm of number x
 */
/*
 * Overview of variables used:
 * dil:  total number of iterations
 * cl:   current iteration
 * xmm0: accumulator for result
 * xmm1: numerator
 * xmm2: denominator
 * xmm3: x - 1
 * xmm4: 1
 */
log_asm_taylor: 
    
    xor cl, cl

    //xmm0: (x-1)
    movss xmm4, dword ptr [rip + .LC0] 
    subss xmm0, xmm4

    movss xmm1, xmm0 //Initialize numerator from xmm2 (= x-1)
    movss xmm2, xmm4 //Initialize denominator from xmm4 (= 1)
    movss xmm3, xmm0

    //first iteration of Taylor series done
    inc cl 

    //loop calculates two iterations of Taylor series at once, first the subtraction step, then the addition step
    .Lloop_long:
    cmp cl, dil
    jae .Lend_log_taylor

    //Increase numerator and denominator, divide, subtract result from xmm0
    mulss xmm1, xmm3
    addss xmm2, xmm4

    movss xmm5, xmm1
    divss xmm5, xmm2
    subss xmm0, xmm5

    //Increase numerator and denominator, divide, add result to xmm0
    mulss xmm1, xmm3
    addss xmm2, xmm4

    movss xmm5, xmm1
    divss xmm5, xmm2
    addss xmm0, xmm5

    add cl, 2
    jmp .Lloop_long
    .Lend_log_taylor:
    ret

/*
 * Function:     log_asm_simd_5iter
 * Purpose:      calculates the natural logarithm of a given number x by using 5 iterations of the taylor
 *               series for an approximation and calculating in parallel with SIMD instructions
 * Parameters:   float x: number to calculate the natural logarithm of  (expected in xmm0)
 * Returns:      float s: natural logarithm of number x
 */
/*
 * Overview of variables used:
 * xmm1: packed numerator [(x-1)², (x-1)³, (x-1)⁴,(x-1)⁵] 
 * xmm2: packed denominator [-1/2,1/3,-1/4,1/5]
 * xmm3: temporary value to fill xmm1
 */
log_asm_simd_5iter:
    
    //xmm0: x-1
    subss xmm0, [rip + .LC0]

    //xmm1: fill the numerator with multiplying a temp value by (x-1) storing the result in the vector,
    //shift it to the left and repeat
    movss xmm3, xmm0 
    mulss xmm3, xmm0
    movss xmm1, xmm3
    pslldq xmm1, 4
    mulss xmm3, xmm0
    movss xmm1, xmm3
    pslldq xmm1, 4
    mulss xmm3, xmm0
    movss xmm1, xmm3
    pslldq xmm1, 4
    mulss xmm3, xmm0
    movss xmm1, xmm3

    //xmm2: load constant for denominator
    movups xmm2, [rip + .LC6] 
    
    //xmm1: calculate division of numerator and denominator
    mulps xmm1, xmm2

    //xmm1: horizontally add results to lower 32 bit
    haddps xmm1, xmm1
    haddps xmm1, xmm1
    psrldq xmm1, 12

    //add result to first taylor iteration
    addss xmm0, xmm1
    ret

/*
 * Function:     log_asm_simd
 * Purpose:      calculates the natural logarithm of a given number x by using the taylor series for an approximation
                 and calculating in parallel with SIMD instructions
 * Parameters:   float  x: number to calculate the natural logarithm of   (expected in xmm0)
                 ushort i: number of iterations                            (expected in dil)
 * Returns:      float  s: natural logarithm of number x
 */
/*
 * Overview of variables used:
 * dil:  total iterations
 * cl:   current iteration
 * xmm0: (x-1)
 * xmm1: packed numerator [(x-1), (x-1)², (x-1)³, (x-1)⁴] 
 * xmm2: packed denominator [-2, 3, -4, 5]
 * xmm3: temporary value to fill xmm1
 * xmm5: packed numerator factor [(x-1)⁴, (x-1)⁴, (x-1)⁴, (x-1)⁴]
 * xmm6: packed denominator factor [-4, 4, -4, 4]
 * xmm7: packed accumulator for result
 */
log_asm_simd:
    
    xor cx, cx
    pxor xmm7, xmm7

    //xmm0: x - 1
    subss xmm0, [rip + .LC0]

    //first iteration of Taylor series done
    inc cx

    //xmm1: fill the numerator with multiplying a temp value by (x-1) storing the result in the vector, 
    //shift it to the left and repeat
    movss xmm3, xmm0
    mulss xmm3, xmm0
    movss xmm1, xmm3
    pslldq xmm1, 4
    mulss xmm3, xmm0
    movss xmm1, xmm3
    pslldq xmm1, 4
    mulss xmm3, xmm0
    movss xmm1, xmm3
    pslldq xmm1, 4

    //xmm5: fill with [(x-1)⁴, (x-1)⁴, (x-1)⁴, (x-1)⁴]
    shufps xmm5, xmm3, 0x00

    //finish filling xmm1 with (x-1)⁵
    mulss xmm3, xmm0
    movss xmm1, xmm3

    //xmm2: load constant [-2, 3, -4, 5]
    movups xmm2, [rip + .LC5]

    //xmm6: load constant [-4, 4, -4, 4]
    movups xmm6, [rip + .LC7]
    
    .Lbegin_log_simd:
    cmp cx, di
    jae .Lend_log_simd
    
    //xmm7: divide numerator by denominator and add onto accumulator
    movups xmm3, xmm1 
    divps xmm3, xmm2
    addps xmm7, xmm3

    //increase numerator and denominator
    mulps xmm1, xmm5
    addps xmm2, xmm6

    add cx, 4
    jmp .Lbegin_log_simd

    .Lend_log_simd:
    //xmm7: horizontally add results to lower 32 bit
    haddps xmm7, xmm7
    haddps xmm7, xmm7
    psrldq xmm7, 12

    //add result to first taylor iteration
    addss xmm0, xmm7
    ret

/*
 * Function:     sqrt_asm_heron
 * Purpose:      calculates the sqrt of a given number x by using the heron's method to approximate
 * Parameters:   float  x: number to calculate the sqrt of              (expected in xmm0)
 *               ushort i: number of iterations                          (expected in dil)
 * Returns:      float  s: square root of number x
 */
sqrt_asm_heron:
    //xmm2: calculate w_0 = (x+1)/2 is calculated first
    movss xmm2, xmm0
    movd xmm1, dword ptr [rip + .LC1]
    addss xmm2, dword ptr [rip + .LC0]
    mulss xmm2, xmm1

    //formula: w_n+1 = (w_n+x/w_n)/2
    .Lloop:
    //x => xmm3 for calculation
    movss xmm3, xmm0
    divss xmm3, xmm2
    addss xmm2, xmm3
    mulss xmm2, xmm1

    //check whether number of iterations reached
    test dil,dil
    jz .Lend
    dec dil
    jmp .Lloop
    .Lend:
    movss xmm0, xmm2
    ret

/*
 * Function:     sqrt_digit_by_digit
 * Purpose:      calculates the sqrt for a given number x by using the binary digit-by-digit method
 * Parameters:   float x:  number to calculate the sqrt of             (expected in xmm0)
 *               ushort i: number of digits after comma that
 *               should be calculated, must be between 0 and 255       (expected in dil)
 * Returns:      float s: square root of x
 */
 /*
  * Overview of variables used in calculation:
  * rcx: number of digits left to calculate the root for
  * rax: remaining number that is currently being calculated the root of (already shifted correctly)
  * rdx: current two lowest digits to calculate root with
  * xmm2: number x
  * xmm1: factor that shifts x the correct amount of digits, so that after conversion only the digits that should be
  *       considered will be in the general-purpose-register rax
  * xmm0: factor that shifts the result back correctly, so that the comma is at the right place
  * r9:  current rest of the digit-by-digit calculation
  * r10: result that has been calculated so far
  * r11: help variable, used to decide whether next digit in result should be 1 or 0 depending on whether
  *       it fits into the current rest
  *
  */
sqrt_digit_by_digit:

    //saving values before call
    movd ecx, xmm0
    push rcx //Stack 1: number x
    push rdi //Stack 2: number of digits after comma to calculate

    //finding out how many digits have to be calculated before the comma
    sub rsp, 8
    call count_number_digits_before_comma //eax: numbers before comma
    add rsp, 8
    // we need digit pairs, so uneven amount will not work
    test rax, 1
    jz .Leven_amount_digits
    inc rax
    .Leven_amount_digits:

    //find out the number of digits that will be used in calculation in total
    mov rdi, rax
    pop rsi
    push rax //Stack 2: digits before comma
    sub rsp, 8
    call calc_amount_digits_to_calculate
    add rsp, 8

    //calculate the number to multiply our initial x with, so that the most signifcant bits will be in the 48 least
    //signifcant bits after conversion into signed integer
    pop rdi
    mov rcx, rax
    mov rsi, rax
    jmp .Lcalc_numbers_to_multiply
    .Lend_calc_numbers_to_multiply:

    //initializing the values according to description at the beginning
    pop rax
    movd xmm2, eax
    mulss xmm2, xmm1
    cvttss2si rax, xmm2 //rax: number to calculate root for (multiplied by a power of two)
    xor r9, r9 //current rest
    xor r10, r10 //result calculated so far
    xor r11, r11 //help variable

    //Start of calculation loop
    //find next digits to calculate root with
    .Lnext_digits:
        sub rcx, 2 //rcx: digits left to calculate root for
        mov rdx, rax
        shr rdx, cl
        and rdx, qword ptr [rip + .LC11] //rdx: next two digits that will be used in the calculation
        // adjust rest: append the next digits to its right
        shl r9, 2
        or  r9d, edx

        //adjust help variable
        shl r11, 1
        or r11, 1

        //check whether the new help variable fits into the rest
        cmp r11, r9
        jle .Lfits_in_rest
        //not fitting; the next digit of the result is 0 and the adjustment of the help variable needs to be undone
        shl r10,1
        and r11, qword ptr [rip +.LC10]
        jmp .Lcontinue_digit_by_digit_loop

        .Lfits_in_rest:
        //fitting: adjust rest, result & help variable accordingly

        sub r9, r11 // new rest = old rest - help variable
        shl r10, 1
        or r10, 1 // append 1 to the result that we calculated so far

        //adjust help variable
        and r11, qword ptr [rip +.LC10]
        add r11, 2 // add two to the current help variable
        .Lcontinue_digit_by_digit_loop:
        //continue if not all digits have been used so far
        test rcx, rcx
        jnz .Lnext_digits

    .Lend_digit_by_digit:
    cvtsi2ss xmm2, r10
    mulss xmm0, xmm2
    ret
/*
 * Function:     count_number_digits_before_comma
 * Purpose:      counts how many (binary) digits are before the comma
 * Parameters:   float x: number to count digits for                    (expected in xmm0)
 * Returns:      short s: number of binary digits before comma
 */
count_number_digits_before_comma:
    movd rax, xmm0
    shr rax, 23
    cmp rax, 127
    jl .Lzero_before_comma
    sub rax, 126
    ret
    .Lzero_before_comma:
    xor rax, rax
    ret
/*
 * Section:      .Lcalc_numbers_to_multiply
 * Belongs to:   sqrt_digit_by_digit
 * Purpose:      calculates the number you need to multiply for digit-by-digit, so that the (max) 48 most significant
 *               bits will be in the register when converting to signed integer, and also calculates the
 *               corresponding number you need to multiply in order to get the comma at the right position
 *               after the digit-by-digit-calculation
 * Needs:        short i:   number of digits before comma                                         (expected in dil)
 *               ushort i2: number of digits in total that should be used for calculation         (expected in sil)
 * Puts:         float x:   number to multiply the number to calculate the root for, so that
 *                          all the digits used in the calculations are withing the lowest
 *                          48 bits in a general-purpose-register after converting (x= 2^exp)     (put in xmm1)
 *               float x2:  the corresponding number to x that puts the comma at the
 *                          right place again after digit-by-digit calculation
 *                          (=2^(-exp of x/2))                                                     (put in xmm0)
 */
.Lcalc_numbers_to_multiply:
    //127 = exponent 0 in float
    mov eax, 127
    mov edx, eax
    //more than 48 bits before comma?
    cmp dil, 48
    jb .Lsmall_number
    //number too big, only take the most significant 48 bits
    sub dil, 48
    sub al, dil
    shr dil, 1
    add dl, dil
    jmp .Llast_steps_calc_numbers_to_multiply
    .Lsmall_number:
    //number does not have more than 48 bits before comma, now digits after comma become relevant
    sub sil, dil
    add al, sil
    shr sil, 1
    sub dl, sil
    .Llast_steps_calc_numbers_to_multiply:
    //store in xmm register
    shl eax, 23
    movd xmm1, eax
    shl edx, 23
    movd xmm0, edx
    jmp .Lend_calc_numbers_to_multiply

/*
 * Function:     calc_amount_digits_to_calculate
 * Purpose:      calculates the amount of digits that should be used in digit-by-digit calculation in total (max. 48)
 * Parameters:   short i:   number of digits before comma                                         (expected in dil)
 *               ushort i2: number of digits that should be calculated after comma, if possible   (expected in sil)
 * Returns:      short x:   number of digits that should be used in digit-by-digit calculation in total
 */
calc_amount_digits_to_calculate:
    cmp dil, 48
    jb .Lless_than_48
    .Lreturn_48:
    mov rax, 48
    ret
    .Lless_than_48:
    shl rsi, 1
    lea rax, [rdi+1*rsi]
    cmp rax, 48
    ja .Lreturn_48
    ret


