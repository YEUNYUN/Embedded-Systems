PROCESSOR 18F8722

#include <xc.inc>

; CONFIGURATION (DO NOT EDIT)
; CONFIG1H
CONFIG OSC = HSPLL      ; Oscillator Selection bits (HS oscillator,PLL enabled (Clock Frequency = 4 x FOSC1))
CONFIG FCMEN = OFF      ; Fail-Safe Clock Monitor Enable bit (Fail-Safe Clock Monitor disabled)
CONFIG IESO = OFF       ; Internal/External Oscillator Switchover bit (Oscillator Switchover mode disabled)
; CONFIG2L
CONFIG PWRT = OFF       ; Power-up Timer Enable bit (PWRT disabled)
CONFIG BOREN = OFF      ; Brown-out Reset Enable bits (Brown-out Reset disabled in hardware and software)
; CONFIG2H
CONFIG WDT = OFF        ; Watchdog Timer Enable bit (WDT disabled (control is placed on the SWDTEN bit))
; CONFIG3H
CONFIG LPT1OSC = OFF    ; Low-Power Timer1 Oscillator Enable bit (Timer1 configured for higher power operation)
CONFIG MCLRE = ON       ; MCLR Pin Enable bit (MCLR pin enabled; RE3 input pin disabled)
; CONFIG4L
CONFIG LVP = OFF        ; Single-Supply ICSP Enable bit (Single-Supply ICSP disabled)
CONFIG XINST = OFF      ; Extended Instruction Set Enable bit (Instruction set extension and Indexed Addressing mode disabled (Legacy mode))
CONFIG DEBUG = OFF      ; Disable In-Circuit Debugger


GLOBAL var1
GLOBAL var2
GLOBAL counter
GLOBAL var3
GLOBAL state
GLOBAL output
GLOBAL dig1
GLOBAL dig2
GLOBAL dig3
GLOBAL dig4
GLOBAL dig5
GLOBAL dig6
GLOBAL state0
GLOBAL state1
GLOBAL state2
GLOBAL state3
GLOBAL state4
GLOBAL state5
GLOBAL stateminone



; Define space for the variables in RAM
PSECT udata_acs
var1:
     DS 1 ; Allocate 1 byte for var1
var2:
     DS 1
var3:
     DS 1
state:
     DS 1
counter:
     DS 1
state1:
     DS 1
state2:
     DS 1
state3:
     DS 1
state4:
     DS 1
state5:
     DS 1
state0:
     DS 1
output:
     DS 1
dig1:
     DS 1
dig2:
     DS 1
dig3:
     DS 1
dig4:
     DS 1
dig5:
     DS 1
dig6:
     DS 1
stateminone:
     DS 1
outerLoop:
     DS 1
innerLoop2:
     DS 1





PSECT resetVec,class=CODE,reloc=2
resetVec:
     goto       main

PSECT CODE

main:
     call init
     call loop


init:

     clrf var1; var1 = 0
     clrf var2   ; var2 = 0
     clrf var3
     clrf state
     clrf output
     clrf dig1
     clrf dig2
     clrf dig3
     clrf dig4
     clrf dig5
     clrf dig6
     clrf state0
     clrf state1
     clrf state2
     clrf state3
     clrf state4
     clrf state5
     clrf stateminone
     clrf outerLoop
     clrf innerLoop2
     movlw 2
     movwf dig1

     movlw 5
     movwf dig2

     movlw 4
     movwf dig3

     movlw 6
     movwf dig4

     movlw 2
     movwf dig5

     movlw 2
     movwf dig6



     clrf TRISC
     clrf TRISD
     setf TRISE

     setf PORTC
     setf LATC
     setf PORTD
     setf LATD
     call busy_wait
     clrf PORTC
     clrf LATC
     clrf PORTD
     clrf LATD


     return
busy_wait:
     movlw 19
     movwf var2
     movlw 39
     movwf var1
     movlw 5
     movwf counter


     outer_loop_start:
        loop_start:
                movlw 68
                movwf var3
            innerloop_2start:

                decfsz var3,1
                bnc innerloop_2start
            incf var1
            bnc loop_start
        decfsz var2
        bra outer_loop_start
     
     movlw 5
     movwf var3
     return
loop:
     call operation
     movff dig1, PORTC
     call operation
     movff dig2, PORTC
     call operation
     movff dig3, PORTC
     call operation
     movff dig4, PORTC
     call operation
     movff dig5, PORTC
     call operation
     movff dig6, PORTC
     goto loop

check_r7:
     btfsc PORTE,7
     goto cont
     clrf state
     goto pause

check_r72:
     btfsc PORTE,7
     goto cont2
     clrf state
     movlw 0x1
     movwf stateminone
     goto cont ;

operation:
     btfsc state,7
     goto check_r7
cont:
     movf PORTE,0
     andlw 10000000B
     movwf state

     goto next_in_seq

pause:
     btfsc state,7
     goto check_r72 
cont2:     
     movf PORTE,0
     andlw 10000000B
     movwf state
     call next_in_seq
     btfsc stateminone,0
     goto next_in_seq
     goto pause

next_in_seq:
update_re0:
     btfsc state0,0
     call check_re0
     movf PORTE,0
     andlw 00000001B
     movwf state0

update_re1:
     btfsc state1,1
     call check_re1
     movf PORTE,0
     andlw 00000010B
     movwf state1

update_re2:
     btfsc state2,2
     call check_re2
     movf PORTE,0
     andlw 00000100B
     movwf state2

update_re3:
     btfsc state3,3
     call check_re3
     movf PORTE,0
     andlw 00001000B
     movwf state3

update_re4:
     btfsc state4,4
     call check_re4
     movf PORTE,0
     andlw 00010000B
     movwf state4

update_re5:
     btfsc state5,5
     call check_re5
     movf PORTE,0
     andlw 00100000B
     movwf state5

     goto loop_500ms




loop_500ms:
    movlw 244       
    movwf outerLoop
outerLoop2:            



innerLoop:           
    NOP               
    NOP
    NOP
    NOP
    NOP
    decfsz innerLoop2
    goto innerLoop
    decfsz outerLoop
    goto outerLoop2
    goto led




led:
    clrf stateminone 
    btg PORTD,0
     return

check_re0:
     btfsc PORTE,0
     return
     clrf state0
     incf dig1
     movlw 0x0A
     cpfseq dig1
     return
     clrf dig1
     return
check_re1:
     btfsc PORTE,1
     return
     clrf state1
     incf dig2
     movlw 0x0A
     cpfseq dig2
     return
     clrf dig2
     return
     
check_re2:
     btfsc PORTE,2
     return
     clrf state2
     incf dig3
     movlw 0x0A
     cpfseq dig3
     return
     clrf dig3
     return
check_re3:
     btfsc PORTE,3
     return
     clrf state3
     incf dig4
     movlw 0x0A
     cpfseq dig4
     return
     clrf dig4
     return
check_re4:
     btfsc PORTE,4
     return
     clrf state4
     incf dig5
     movlw 0x0A
     cpfseq dig5
     return
     clrf dig5
     return
check_re5:
     btfsc PORTE,5
     return
     clrf state5
     incf dig6
     movlw 0x0A
     cpfseq dig6
     return
     clrf dig6
     return


end resetVec