// ============================ //
// Do not edit this part!!!!    //
// ============================ //
// 0x300001 - CONFIG1H
#pragma config OSC = HSPLL      // Oscillator Selection bits (HS oscillator,
                                // PLL enabled (Clock Frequency = 4 x FOSC1))
#pragma config FCMEN = OFF      // Fail-Safe Clock Monitor Enable bit
                                // (Fail-Safe Clock Monitor disabled)
#pragma config IESO = OFF       // Internal/External Oscillator Switchover bit
                                // (Oscillator Switchover mode disabled)
// 0x300002 - CONFIG2L
#pragma config PWRT = OFF       // Power-up Timer Enable bit (PWRT disabled)
#pragma config BOREN = OFF      // Brown-out Reset Enable bits (Brown-out
                                // Reset disabled in hardware and software)
// 0x300003 - CONFIG1H
#pragma config WDT = OFF        // Watchdog Timer Enable bit
                                // (WDT disabled (control is placed on the SWDTEN bit))
// 0x300004 - CONFIG3L
// 0x300005 - CONFIG3H
#pragma config LPT1OSC = OFF    // Low-Power Timer1 Oscillator Enable bit
                                // (Timer1 configured for higher power operation)
#pragma config MCLRE = ON       // MCLR Pin Enable bit (MCLR pin enabled;
                                // RE3 input pin disabled)
// 0x300006 - CONFIG4L
#pragma config LVP = OFF        // Single-Supply ICSP Enable bit (Single-Supply
                                // ICSP disabled)
#pragma config XINST = OFF      // Extended Instruction Set Enable bit
                                // (Instruction set extension and Indexed
                                // Addressing mode disabled (Legacy mode))
#pragma config DEBUG = OFF      // Disable In-Circuit Debugger

// Timer Related Definitions
#define KHZ 1000UL
#define MHZ (KHZ * KHZ)
#define _XTAL_FREQ (40UL * MHZ)
// ============================ //
//             End              //
// ============================ //
#include <xc.h>

// ============================ //
//        DEFINITIONS           //
// ============================ //

// You can write struct definitions here...

// ============================ //
//          GLOBALS             //
// ============================ //
unsigned char interrupt_for_350ms = 0;//This will be incremented for every TIMER0 interrupt that is produced every 5ms
unsigned char interrupt_for_500ms = 0;//This will be incremented for every TIMER0 interrupt that is produced every 5ms
unsigned char interrupt_for_1000ms = 0;
volatile int total_score = 0;
unsigned char score = 100;
unsigned char HIPPO_SIZE = 1;
unsigned char HIPPO = 7; //it is the hippo's head index
//the below 4 declarations are for 7-segment display
unsigned char thousand;
unsigned char hundreds;
unsigned char tens;
unsigned char units;
// You can write globals definitions here...

// ============================ //
//          FUNCTIONS           //
// ============================ //

//THE twos_power_func_minus_1 FUNCTION CANCELLED. I misunderstood that 
//hippo is starting from RD0 to RD7, but the reverse is correct, hippo is 
//starting from RD7 to RD0. So I wrote a new function called hippos_initial_location
//THIS FUNCTION NO LONGER SERVING
unsigned char twos_power_func_minus_1(unsigned char val){
    unsigned char i=0;
    unsigned char ret_val=1;
    for(;i<val;i++){   
        ret_val*=2;
    }
    return ret_val;
}
/*
 *the below function is there because for every round (when hippo's size is change from 1->2 or 2->3 etc..)
 * to show hippo on PORTD, there should be a calculation like twos_power_func_minus_1.
 * For example: 
 * when hippo's size is 1: PORTD[7:1]=100000 ->the value of this binary representation is:128
 * when hippo's size is 2: PORTD[7:1]=110000 ->the value of this binary representation is:128+64
 * when hippo's size is 3: PORTD[7:1]=111000 ->the value of this binary representation is:128+64+32
 * when hippo's size is 4: PORTD[7:1]=111100 ->the value of this binary representation is:128+64+32+16
 * when hippo's size is 5: PORTD[7:1]=111110 ->the value of this binary representation is:128+64+32+16+8
 * 
 * As you can see above, to fill PORTD correctly there should be such a mechanism:
 */ 
//OUR NEW FUNCTION, THE LOGIC IS COMING FROM BINARY ARITHMETIC
unsigned char hippos_initial_location(unsigned char val){
    if(val == 7){
        return 128;
    }
    else if(val == 6){
        return 128+64;
    }
    else if(val == 5){
        return 128+64+32;
    }
    else if(val == 4){
        return 128+64+32+16;
    }
    else if(val == 3){
        return 128+64+32+16+8;
    }
    else if(val == 2){
        return 128+64+32+16+8+4; //it will not be used
    }
    else if(val == 1){
        return 128+64+32+16+8+4+2; //it will not be used
    }

}

/**
 * this function is for arranging PORTH and PORTJ so that 
 * score can be written to the 7-segment display
 */
void write_to_segment(unsigned char val, unsigned char segment_no){
    if(segment_no==0){
        //H3 enable, H2, H1, H0 disabled
        LATH = 0x08;
    }
    else if(segment_no==1){
        //H2 enable, H3, H1, H0 disabled
        LATH = 0x04;
    }
    else if(segment_no==2){
        //H1 enable, H3, H2, H0 disabled
        LATH = 0x02;
    }
    else if(segment_no==3){
        //H0 enable, H3, H1, H2 disabled
        LATH = 0x01;
    }
    
    if(val==0){
        //J6 disabled
        LATJ = 0x3F;
    }
    else if(val==1){
        //J1-2 enabled
        //
        LATJ = 0x06;
    }
    else if(val==2){
        //J2-5 disabled
        LATJ = 0x5B;
    }
    else if(val==3){
        //J4-5 disabled
        LATJ = 0x4F;
    }
    else if(val==4){
        //J0-3-4 disabled
        LATJ = 0x66;
    }
    else if(val==5){
        //J1-4 disabled
        LATJ = 0x6D;
    }
    else if(val==6){
        //J1 disabled
        LATJ = 0x7D;
    }
    else if(val==7){
        //J3-4-6 disabled
        LATJ = 0x07;
    }
    else if(val==8){
        //all of them enable
        LATJ = 0x7F;
    }
    else if(val==9){
        //J3-4 disabled
        LATJ = 0x6F;
    }
    

}
void write_to_seven_segment(){
    unsigned char thousand = (total_score / 1000) % 10;     
    unsigned char hundreds = (total_score / 100)%10;
    unsigned char tens = (total_score / 10) % 10; 
    //unsigned char units = total_score % 10;
    write_to_segment(0, 0);
    __delay_ms(5);
    write_to_segment(tens, 1);
    __delay_ms(5);
    write_to_segment(hundreds, 2);
    __delay_ms(5);
    write_to_segment(thousand, 3);
    __delay_ms(5);
    
}

// You can write function definitions here...

// ============================ //
//   INTERRUPT SERVICE ROUTINE  //
// ============================ //
__interrupt(high_priority)
void HandleInterrupt()
{
    if (INTCONbits.INT0IF) {  // If received interrupt is from INT0 (RBO). It checks for the flag
        
        /*
         S-6 With a single press cycle the hippo will advance only one square.
         */
        
        
        /*When PORTB is pressed, Hippo should advance. Think this exapmle:
         * Hippo's size is 1, hippo is on zeroth index, and PORTB is pressed. Now hippo will be in the first index on PORTD.
         * Then another PORTB is pressed, now hippo is on the second index so on...
         * Think that:
         * hippo is at seventh index: PORTD[7:1] = 100000, value of this binary representation=128
         * hippo is at sixth index: PORTD[7:1] =   010000, value of this binary representation=64
         * hippo is at fifth index: PORTD[7:1] =   001000, value of this binary representation=32
         * hippo is at fourth index: PORTD[7:1] =  000100, value of this binary representation=16
         * hippo is at third index: PORTD[7:1] =   000010, value of this binary representation=8
         * hippo is at second index: PORTD[7:1] =  000001, value of this binary representation=4
         * As you can see above PORTD's value is divided by 2 every time. So we should divide PORTD's value.
         * But an important problem arising here, initially I used to divide LATD by 2, it is wrong approach because
         * PORTD0 is led index and it is changing for every 500ms, it causes wrong results.
         * So we should just divide LATD[7:1] by two. For that we should mask out RD7, then divide the rest by two.
         */
        //LATD /=2;
        unsigned char original = PORTD;
        unsigned char data_1_to_7 = original & 0xFE; //mask out RD0 (bit 0), keep RD1?RD7
        unsigned char shifted = (data_1_to_7 >> 1); //shift right (divide)
        LATD = (shifted) | (original & 0x01);  //updated RD7:RD1 + preserve RD0
        HIPPO--; //hippo should be decreased, it is the head index of hippo, every time interrupt came it should be decreased
        if(HIPPO == 0){
                //disable interrupts
                INTCONbits.INT0IE = 0;    //enable INT0 external interrupt, enable PORTB0
                INTCONbits.GIE = 0;       //enable global interrupts, enable CPU to respond to interrupt
                INTCONbits.TMR0IE = 0;  //enable TMR0 interrupt
                INTCONbits.GIE = 0;     //enable global interrupts
                
            }
        INTCONbits.INT0IF = 0;
    }
    
    if (INTCONbits.TMR0IF) {  //if received interrupt is from TIMER0
        TMR0H = 0x3C;     
        TMR0L = 0xAF;
        
        interrupt_for_350ms++; //these are counters to handle for determined time interrupts
        interrupt_for_500ms++;
        interrupt_for_1000ms++;
        // Handle 330ms interrupt
        if (interrupt_for_350ms >= 70) {
            //hippo will go down
            /*
            *here we are doing the same but reverse logic that is done in the interrupt routine for PORTB.
            *hippo should go down, to show it on PORTD, we should multiply the PORTD[7:1] by two.
            * 
            */
            HIPPO++; 
            if(HIPPO != 9-HIPPO_SIZE){
                
                //LATD *=2;
                unsigned char original = PORTD;
                unsigned char data_1_to_7 = original & 0xFE;//mask out RD0 (bit 0), keep RD1:7
                unsigned char shifted = (data_1_to_7 << 1);//multiply RD1:7 by 2, keep in bits 1:7
                LATD = (shifted) | (original & 0x01);//preserve RD0 + updated RD7:1
            }
            else{
                //when hippo came to the below of the PORTD, it should stay here. so the increased value is decreased here
                //to make each other notr.
                HIPPO--;
            }
            
            
            interrupt_for_350ms = 0;
        }

        //handle 500ms interrupt
        if (interrupt_for_500ms >= 100) {
            //toggle RD0(prize) every 500ms
            PORTDbits.RD0 ^= 1;
            interrupt_for_500ms = 0;
        }
        
        
        //handle 1000ms interrupt
        if (interrupt_for_1000ms >= 200) {
            if(score!=0){
                score-=10;
            }
            interrupt_for_1000ms = 0;
        }

        INTCONbits.TMR0IF = 0;
    }
    
    
    
}

// ============================ //
//            MAIN              //
// ============================ //
void main()
{
    /*
     *  Initialization
 S-13 All LEDs should be cleared. ++++++done
 S-14 Interrupt and I-O-related chip states should be set. ++++++done
 S-15 7-segment display should show zeroes. +++++done 
 S-16 The system should wait one second, enable interrupts, and start the game loop ++++done

     */
    //Clear all LEDs
    LATD = 0x00; 
    LATB = 0x00;
    LATJ = 0x00;
    LATH = 0x00;
    
    
    
    
    
    
    //arrange PORTB0 interrupt
    TRISBbits.TRISB0 = 1;     //set RB0 (INT0) as input
    INTCON2bits.INTEDG0 = 1;  //interrupt will occur when button pressed; it is INT EDG(edge) 0
    INTCONbits.INT0IF = 0;    //clear INT0 flag ; clear 'INT0 Interrupt Flag' to a fresh start
    
    
    
    //arrange TIMER0 interrupt
    
    T0CON = 0b10001000;  //TMR0ON=1, 16-bit
    TMR0H = 0x3C;         
    TMR0L = 0xAF;
    INTCONbits.TMR0IF = 0; //clear TIMER0 flag

    10110000
    
    //make PORTD/J/H output
    TRISD = 0x00; 
    TRISJ = 0x00;
    TRISH = 0x00;
     //handle with PORTH and PORTJ
    write_to_segment(0, 0);
    write_to_segment(0, 1);
    write_to_segment(0, 2);
    write_to_segment(0, 3);
  
    __delay_ms(1000);
    //enable interrupts
    INTCONbits.INT0IE = 1;    //enable INT0 external interrupt, enable PORTB0
    INTCONbits.GIE = 1;       //enable global interrupts, enable CPU to respond to interrupt
    INTCONbits.TMR0IE = 1;  //enable TMR0 interrupt
    
    //start the game loop
    
    //SHOW PRIZE INITIALLY
    while(1){
        score = 100;
        //refresh round
        if(HIPPO_SIZE!=6){//soft reset
            HIPPO=8-HIPPO_SIZE;
        }
        else{ //hard reset
            HIPPO_SIZE=1;
            HIPPO=7;
        }
        //put the hippo at its initial state when round is started.
        LATD = hippos_initial_location(HIPPO) + 1; //+1 is for led
        //for seperate rounds (first, second, third rounds etc...))
        while(1){ 
            unsigned char tr = twos_power_func_minus_1(HIPPO); //THIS LINE IS UNNECESSARY, I PUT THIS AS NOP TO BE ABLE TO PUT BREAKPOINT
            //to write 7-segment display
            write_to_seven_segment();
            
            if(HIPPO == 0){
                HIPPO_SIZE++; //can be taken into soft reset
                HIPPO=7;//can be deleted
                break;
            }
            
        }
        total_score+=score;
        

        LATD = 0xFF;
        for(int i=0; i<20; i++){
            write_to_seven_segment();
        }    
        LATD = 0x00;
        for(int i=0; i<20; i++){
            write_to_seven_segment();
        }    
        LATD = 0xFF;
        for(int i=0; i<20; i++){
            write_to_seven_segment();
        }    
        LATD = 0x00;
        for(int i=0; i<20; i++){
            write_to_seven_segment();
        }    
        LATD = 0xFF;
        for(int i=0; i<20; i++){
            write_to_seven_segment();
        }    
        
            
        interrupt_for_350ms=0; //these are counters to handle for determined time interrupts
        interrupt_for_500ms=0;
        interrupt_for_1000ms=0;
        
        
        
        
        
        //enable interrupts
        INTCONbits.INT0IE = 1;    //enable INT0 external interrupt, enable PORTB0
        INTCONbits.GIE = 1;       //enable global interrupts, enable CPU to respond to interrupt
        INTCONbits.TMR0IE = 1;  //enable TMR0 interrupt
        INTCONbits.TMR0IF = 0; //clear TIMER0 flag
        INTCONbits.INT0IF = 0;    //clear INT0 flag ; clear 'INT0 Interrupt Flag' to a fresh start

        
    }
}
