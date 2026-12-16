; fds.asm - flight program for the toy FDS processor.
;
; Every frame it sends:  SYNC_HI SYNC_LO  COUNTER  4 x SAMPLE  CHECKSUM
; The sync marker is not hard-coded: it is read from the STATE VECTOR,
; a small table of settings in RAM. Corrupt one bit there and the
; ground station hears the carrier but cannot find a single frame.

; ---------------------------------------------------------------- reset
        .org 0x000
reset:  JMP start              ; reset vector: the CPU starts here

; ------------------------------------------------- special registers
; 0x001..0x07F are "registers" kept in ordinary RAM (the real FDS had 128).

; ------------------------------------------------------ state vector
        .org 0x080
sv_sync_hi: .word 0x1ACF       ; sync marker, high half
sv_sync_lo: .word 0xFC1D       ; sync marker, low half
sv_nsamp:   .word 4            ; samples per frame

; ------------------------------------------------------- flight code
        .org 0x100
start:  LDI 0
        STA fcnt

frame:  PET                    ; tell the watchdog we are alive
        JSR sendsync           ; PDP-8 style subroutine call
        LDA fcnt               ; frame counter
        OUT
        ADD one
        STA fcnt

        LDI 0
        STA csum
        LDA sv_nsamp
        STA n
        LDA bufbase            ; the buffer lives in the upper bank,
        STA bufp               ; reachable only through a pointer

sample: IN 0                   ; read the instrument
        STX bufp               ; keep a copy in the upper bank
        OUT                    ; and send it
        XOR csum               ; running checksum
        STA csum
        LDA bufp
        ADD one
        STA bufp
        LDA n
        SUB one
        STA n
        JNZ sample

        LDA csum
        OUT
        WAIT                   ; end of frame
        JMP frame

; send the sync marker taken from the state vector
sendsync: .var 0               ; JSR stores the return address here
        LDA sv_sync_hi
        OUT
        LDA sv_sync_lo
        OUT
        JMI sendsync           ; return

; ---------------------------------------------------------------- data
one:     .word 1
fcnt:    .var  0
csum:    .var  0
n:       .var  0
bufp:    .var  0
bufbase: .word 0x1000          ; start of the upper bank
