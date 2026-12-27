/* The pack `user guide`: the ways in from the firmware's guide screen. No instruction of the firmware stands here. */
.text
.align 2
/* In place of the allocation of a tile's picture: P3 the tile, R6 its bytes. Answers R0, and CC set when it is 0. */
.global op1f_ug_alloc_stub
.type op1f_ug_alloc_stub, STT_FUNC
op1f_ug_alloc_stub:
    [--SP] = RETS;
    SP += -12;
    R0 = P3;
    R1 = R6;
    CALL op1f_ug_alloc;
    SP += 12;
    RETS = [SP++];
    CC = R0 == 0;
    RTS;
.size op1f_ug_alloc_stub, .-op1f_ug_alloc_stub

/* In place of giving a tile's picture back: P3 the tile, R7 zero. */
.global op1f_ug_free_stub
.type op1f_ug_free_stub, STT_FUNC
op1f_ug_free_stub:
    [--SP] = RETS;
    SP += -12;
    R0 = P3;
    CALL op1f_ug_free;
    SP += 12;
    RETS = [SP++];
    [P3 + 0x28] = R7;
    RTS;
.size op1f_ug_free_stub, .-op1f_ug_free_stub

/* The test for a picture of the left column, which stands still and fades. The firmware compares its right edge with
 * 320, which holds in the first chapter only: a chapter lies 480 to the right of the one before. Ours compares the edge
 * within the chapter. P4 the tile, R2 its right edge; R0, R3 and P1 are free here. */
.global op1f_ug_left
.type op1f_ug_left, STT_FUNC
op1f_ug_left:
    R3 = R2;
    R0 = 480 (X);
1:  CC = R3 < R0;
    IF CC JUMP 2f;
    R3 = R3 - R0;
    JUMP.S 1b;
2:  R0 = 320 (X);
    CC = R3 <= R0;
    IF CC JUMP 3f;
    P1.H = 0x8fc2;
    P1.L = 0xc382;
    JUMP (P1);
3:  P1.H = 0x8fc2;
    P1.L = 0xc44c;
    JUMP (P1);
.size op1f_ug_left, .-op1f_ug_left

.section .bss
.balign 4
.global op1f_ug_read_room
.type op1f_ug_read_room, STT_OBJECT
op1f_ug_read_room:
    .space 20
.size op1f_ug_read_room, .-op1f_ug_read_room
