/* r3 points to eight aligned vectors, r4 is the number of double steps.
 * All 32 streams are independent. Each even-pipe shift or XOR has eight
 * cycles until its next consumer. No loads or channel reads in the loop. */
.text
.global run_block
.type run_block, @function
run_block:
.macro load reg, offset
    lqd $\reg, \offset($3)
.endm
    load 10,0
    load 11,16
    load 12,32
    load 13,48
    load 14,64
    load 15,80
    load 16,96
    load 17,112

.macro stage op, bits, last=0
    .irp i,0,1,2,3,4,5,6,7
        \op $2\i,$1\i,\bits
        lnop
    .endr
    .irp i,0,1,2,3,4,5,6
        xor $1\i,$1\i,$2\i
        lnop
    .endr
    xor $17,$17,$27
    .if \last
.Lbranch:
        brnz $4,.Lstep
    .else
        lnop
    .endif
.endm

.balign 128
.Lstep:
    ai $4,$4,-1
    hbrr .Lbranch,.Lstep
    stage shli,13
    stage rotmi,-17
    stage shli,5
    stage shli,13
    stage rotmi,-17
    stage shli,5,1
    stqd $10,0($3)
    stqd $11,16($3)
    stqd $12,32($3)
    stqd $13,48($3)
    stqd $14,64($3)
    stqd $15,80($3)
    stqd $16,96($3)
    stqd $17,112($3)
    bi $0
.size run_block, .-run_block
