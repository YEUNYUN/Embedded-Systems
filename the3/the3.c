 #ifdef        __cplusplus
extern "C" {
#endif

#include <xc.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define _XTAL_FREQ   40000000

#pragma config  OSC = HSPLL, FCMEN = OFF, IESO = OFF
#pragma config  PWRT = OFF, BOREN = OFF, BORV = 3
#pragma config  WDT = OFF, WDTPS = 32768
#pragma config  MODE = MC, ADDRBW = ADDR20BIT, DATABW = DATA16BIT, WAIT = OFF
#pragma config  CCP2MX = PORTC, ECCPMX = PORTE, LPT1OSC = OFF, MCLRE = ON
#pragma config  STVREN = ON, LVP = OFF, BBSIZ = BB2K, XINST = OFF
#pragma config  CP0 = OFF, CP1 = OFF, CP2 = OFF, CP3 = OFF, CP4 = OFF, CP5 = OFF
#pragma config  CP6 = OFF, CP7 = OFF
#pragma config  CPB = OFF, CPD = OFF
#pragma config  WRT0 = OFF, WRT1 = OFF, WRT2 = OFF, WRT3 = OFF, WRT4 = OFF
#pragma config  WRT5 = OFF, WRT6 = OFF, WRT7 = OFF
#pragma config  WRTC = OFF, WRTB = OFF, WRTD = OFF
#pragma config  EBTR0 = OFF, EBTR1 = OFF, EBTR2 = OFF, EBTR3 = OFF, EBTR4 = OFF
#pragma config  EBTR5 = OFF, EBTR6 = OFF, EBTR7 = OFF
#pragma config  EBTRB = OFF
#pragma config DEBUG = ON


#ifdef        __cplusplus
}
#endif
//Variable initializations
int total_fee = 0;
unsigned char units = 0;
unsigned char tens = 0;
unsigned char hundreds = 0;
unsigned char thousand = 0;
int qhead=0;
int qtail=0;
int message_count = 0;
char messqueue[16][16];
char message_to_sent[16];
int message_flag = 0;


void messagequeueinitialize(){ //initialize message queue
    for(int i =0;i < 16;i++){
        for(int j=0; j<16;j++){
            messqueue[i][j] = '\0';
        }
    }
}
void message_queue_enqueue(char * new){ //enqueue message queue
    int i = 0;
    if (message_count == 16){return;}

    else{
        while(new[i] != '\0'){
            messqueue[qtail][i]=new[i];
            i++;
        }
        messqueue[qtail][11]='\0';
        qtail = (qtail+1)%16;
        message_count++;
        //message_flag = 1;
        return;
    }


}

void message_queue_dequeue(){ //dequeue message queue
    int i=0;
    if (message_count==0){
        message_flag=0;
        return;
    }
    else
    {
        while(i<16){
            message_to_sent[i]=messqueue[qhead][i];
            messqueue[qhead][i]='\0';
            i++;
        }
        message_count--;
        qhead = (qhead+1) % 16;
        message_flag = 1;
        return;
    }
}
//Variable initializations
int car_queue[16];
int car_queue_full =0;
int car_queue_empty = 1;
int car_queue_count = 0;
int car_count=0;
int empty_space=40;
int empty_spaceA = 10;
int empty_spaceB = 10;
int empty_spaceC = 10;
int empty_spaceD = 10;
// These are used to disable/enable UART interrupts before/after
// buffering functions are called from the main thread. This prevents
// critical race conditions that result in corrupt buffer data and hence
// incorrect processing
inline void disable_rxtx( void ) { PIE1bits.RC1IE = 0;PIE1bits.TX1IE = 0;}
inline void enable_rxtx( void )  { PIE1bits.RC1IE = 1;PIE1bits.TX1IE = 1;}

/* **** Error outputs and functions **** */

// Prevents the compiler from duplicating the subsequently function
// which is done when the function is called from both the main and ISR
// contexts


/* **** Ring-buffers for incoming and outgoing data **** */
// These buffer functions are modularized to handle both the input and
// output buffers with an input argument.
typedef enum {INBUF = 0, OUTBUF = 1} buf_t;

#define BUFSIZE 128        /* Static buffer size. Maximum amount of data */
uint8_t inbuf[BUFSIZE];   /* Preallocated buffer for incoming data */
uint8_t outbuf[BUFSIZE];  /* Preallocated buffer for outgoing data  */
uint8_t head[2] = {0, 0}; /* head for pushing, tail for popping */
uint8_t tail[2] = {0, 0};

/* Check if a buffer had data or not */
#pragma interrupt_level 2 // Prevents duplication of function
uint8_t buf_isempty( buf_t buf ) { return (head[buf] == tail[buf])?1:0; }
/* Place new data in buffer */
//#pragma interrupt_level 2 // Prevents duplication of function
void buf_push( uint8_t v, buf_t buf) {
    if (buf == INBUF) inbuf[head[buf]] = v;
    else outbuf[head[buf]] = v;
    head[buf]++;
    if (head[buf] == BUFSIZE) head[buf] = 0;

}
/* Retrieve data from buffer */
#pragma interrupt_level 2 // Prevents duplication of function
uint8_t buf_pop( buf_t buf ) {
    uint8_t v;
    if (buf_isempty(buf)) {
         return 0;
    } else {
        if (buf == INBUF) v = inbuf[tail[buf]];
        else v = outbuf[tail[buf]];
        tail[buf]++;
        if (tail[buf] == BUFSIZE) tail[buf] = 0;
        return v;
    }
}

/* **** ISR functions **** */
void receive_isr() {
    PIR1bits.RC1IF = 0;      // Acknowledge interrupt

    buf_push(RCREG1, INBUF); // Buffer incoming byte

}
void transmit_isr() {
    PIR1bits.TX1IF = 0;    // Acknowledge interrupt
    // If all bytes are transmitted, turn off transmission
    if (buf_isempty(OUTBUF)) {
        while(TXSTA1bits.TRMT ==0){}
        TXSTA1bits.TXEN = 0;
    }
    // Otherwise, send next byte
    else {

        TXREG1 = buf_pop(OUTBUF);

    }
}

/*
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

/* Output a string to the outgoing buffer */
void output_str( char *str ) {
    size_t len = strlen(str);
    for(size_t i = 0; i<len ; i++) {
        disable_rxtx();
        buf_push(str[i], OUTBUF);
        enable_rxtx();
    }
}


void put_message_to_array(char message[16]){ //this func is no serving now, it is cancelled
    strcpy(message_to_sent, message);

}
struct car { //our car struct, stores relevant information about a car, many of this will be created
    int plate_number;
    int floor;
    int row;
    int time;
    int sub;
};
struct park { //our park struct, stores all the information in the park. only one instance will be created and used
    uint8_t empty_space;
    uint8_t floor[4][11];
    uint8_t car_count;
    uint8_t car_count_floor[4];
    struct car cars[150]; //time is preferred over memory, this is set to 150 to avoid errors encountered when some runs create a lot of car structs.
};

struct park thepark; //thepark initialize
int counter_for_100ms=0;
int counter_for_500ms=0;
int current_time=0;
int rb4_pressed_to_show_fee=1;
int rb4_pressed_to_show_empty_places=0;
int adc_value = 0;
int adc_ready = 0;
int randomassflag = 0; //it is actually not a random flag, it is set when there is not a message in our message queue, and empty message should be printed
void emptymes(){ //function to send empty messages inside while loop in main
    char message_to_sent_for_empty[8];
    /*
    char emp1 = empty_space%10;
    char emp2 = (empty_space/10);
    sprintf(message_to_sent_for_empty, "$EMP%c%c#", emp2,emp1);
    output_str(message_to_sent_for_empty);
    */
    units = total_fee % 10; //total fee unit digit calculation
    tens = (total_fee / 10) % 10; //total fee tens digit calculation
    hundreds = (total_fee / 100)%10; //total fee hundreds digit calculation
    thousand = (total_fee / 1000) % 10; //total fee thousands digit calculation
    if(empty_space >= 10){
        sprintf(message_to_sent_for_empty, "$EMP%d#", empty_space); // empty message parser
        output_str(message_to_sent_for_empty); //outputs empty message
    }
    else{
        sprintf(message_to_sent_for_empty, "$EMP0%d#", empty_space); // empty message parser
        output_str(message_to_sent_for_empty); //outputs empty message
    }
}
int unit_i=0;
int unit_j=0;

void __interrupt(high_priority) highPriorityISR(void) {

    if (PIR1bits.RC1IF) receive_isr();
    if (PIR1bits.TX1IF) transmit_isr();


    if(INTCONbits.TMR0IF){ //if timer0 interrupt triggered, i.e. if timer0 overflow
        //reload the TMROH and TMROL
        TMR0H = 0x3C;
        TMR0L = 0xAF;



        current_time++; //this value will be assigned to the cars when they park
        counter_for_100ms++; //to determine if 100ms passed
        counter_for_500ms++; //to determine if 500ms passed

        if(counter_for_100ms>=20){ //if 100 ms passed

            message_queue_dequeue(); //dequeue the message queue so that the message will be sent to the simulator for every 100ms
            if(message_flag){

                output_str(message_to_sent); //send message to the simulator
                message_flag = 0;

            }

            else{ // normally here we should print empty message but due errors encountered we do it in a function outside our ISR

                randomassflag =1; //not random, useful. It indicates a emp message should be sent

            }
            counter_for_100ms = 0;
        }
        //unit_i is for writing the fee to the 7segment
        unit_i++;
        if(unit_i == 4){
            unit_i = 0;
        }
        //unit_j is for writing the empty space for A,B,C,D to the 7segment
        unit_j++;
        if(unit_j == 2){
            unit_j = 0;
        }

        INTCONbits.TMR0IF = 0; //clear interrupt flag

    }

    if (INTCONbits.RBIF) {
        //Check if the change was on RB4
        if (PORTBbits.RB4 == 0) {
            //LATD = ~LATD; //for debugging purposes
            rb4_pressed_to_show_fee = ~rb4_pressed_to_show_fee;
            rb4_pressed_to_show_empty_places = ~rb4_pressed_to_show_empty_places;
        }
        //else {
            //Falling edge on RB4

        //}
        //PORTBbits.RB4 =0;

        INTCONbits.RBIF = 0;
    }

    if (PIR1bits.ADIF) {
        if(counter_for_500ms>=100){ //if 500ms passed read the ADC value
            adc_value = ((uint16_t)ADRESH << 8) | ADRESL;
            adc_ready = 1;
            counter_for_500ms=0; //clear the counter

        }

        PIR1bits.ADIF = 0;          //clear interrupt flag
    }
}
void __interrupt(low_priority) lowPriorityISR(void) {}

/* **** Initialization functions **** */
/*
void init_ports() {
     //Port B pin 0: buffer overflow, pin1: buffer underflow, pin2: syntax err
    TRISB = 0xC0;
    PORTB = 0x00;
    TRISB = 0x00;
    // PORTC pin 7 is input, pin 6 is output, rest is input
    TRISC = 0xBF;
    TRISD = 0x00;
    PORTD = 0x00;

}
  */
void init_ports() {
    TRISCbits.TRISC6 = 0;                       // RC6 (TX1) as output for USART transmission
    TRISCbits.TRISC7 = 1;                       // RC7 (RX1) as input for USART reception
    TRISA = 0x00;                               // All PORTA pins as output
    TRISH = 0x10;                               // RH4 as input (ADC), others as output (7-segment digit select)
    PORTA = 0x00;                               // Clear PORTA output
    PORTH = 0x00;                               // Clear PORTH output
    TRISB = 0x10;                               // RB4 as input (button), others as output
    LATB = 0x00;                                // Clear PORTB output latches
    PORTB = 0x00;
    // Clear PORTB output
}
// Choose SPBRG from Table 20.3
#define SPBRG_VAL (21)
void init_serial() {
    // We will configure EUSART1 for 57600 baud
    // SYNC = 0, BRGH = 0, BRG16 = 1. Simulator does not seem to work
    // very well with BRGH=1

    TXSTA1bits.TX9 = 0;    // No 9th bit
    TXSTA1bits.TXEN = 0;   // Transmission is disabled for the time being
    TXSTA1bits.SYNC = 0;
    TXSTA1bits.BRGH = 0;
    RCSTA1bits.SPEN = 1;   // Enable serial port
    RCSTA1bits.RX9 = 0;    // No 9th bit
    RCSTA1bits.CREN = 1;   // Continuous reception
    BAUDCON1bits.BRG16 = 1;

    SPBRGH1 = (SPBRG_VAL >> 8) & 0xff;
    SPBRG1 = SPBRG_VAL & 0xff;
}

void init_interrupts() {
    // Enable reception and transmission interrupts
    enable_rxtx();
    T0CON = 0b10001000; //16 bit timer on, no prescaler
    //the below values calculated for 5ms interrupt triggering
    TMR0H = 0x3C;
    TMR0L = 0xAF;

    TRISBbits.TRISB4 = 1;     //set RB4 (INT0) as input
    INTCON2bits.RBPU = 0;
    INTCONbits.RBIE = 1;    //enable PORTB change interrupt (RB7:RB4)
    INTCONbits.RBIF = 0;    //clear PORTB change interrupt flag
    PORTBbits.RB4 =0;
    uint8_t dum = PORTB;


    TRISHbits.TRISH4 = 1;           //set PORTH4 as input
    ADCON0 = 0b00110001;            //AN12 channel, ADC ON
    ADCON1 = 0b00001110;            //AN12 analog, others digital
    ADCON2 = 0b10111110;            //Right justified, 20TAD, Fosc/64

    PIR1bits.ADIF = 0;              //Clear ADC interrupt flag
    PIE1bits.ADIE = 1;              //Enable ADC interrupt

    INTCONbits.TMR0IF = 0;
    INTCONbits.PEIE = 1;
}

void start_system() { INTCONbits.GIE = 1; }

/* **** Packet task **** */
#define PKT_MAX_SIZE 128 // Maximum packet size. Syntax errors can be large!
#define PKT_HEADER 0x24  // Marker for start-of-packet
#define PKT_END 0x23     // Marker for end-of-packet

// State machine states for packet reception.
typedef enum {PKT_WAIT_HDR, PKT_GET_BODY, PKT_WAIT_ACK} pkt_state_t;
pkt_state_t pkt_state = PKT_WAIT_HDR;
uint8_t pkt_body[PKT_MAX_SIZE]; // Packet data
uint8_t pkt_bodysize;           // Size of the current packet
// Set to 1 when packet is received. Must be set to 0 once packet is processed
uint8_t pkt_valid = 0;
uint8_t pkt_id = 0; // Incremented for every valid packet reception

/* The packet task is responsible from monitoring the input buffer, identify
 * the start marker 0x00, and retrieve all subsequent bytes until the end marker
 * 0xff is encountered. This packet will then be processed by the calc_task()
 * to parse and execute the arithmetic expression. */
void packet_task() {
    disable_rxtx();
    // Wait until new bytes arrive
    if (!buf_isempty(INBUF)) {
        uint8_t v;
        switch(pkt_state) {
        case PKT_WAIT_HDR:
            v = buf_pop(INBUF);
            if (v == PKT_HEADER) {
                // Packet header is encountered, retrieve the rest of the packet
                pkt_state = PKT_GET_BODY;
                pkt_bodysize = 0;
            }
            break;
        case PKT_GET_BODY:
            v = buf_pop(INBUF);
            if (v == PKT_END) {
                // End of packet is encountered, signal calc_task())
                pkt_state = PKT_WAIT_ACK;
                pkt_valid = 1;
            } else if (v == PKT_HEADER) {
                // Unexpected packet start. Abort current packet and restart

                pkt_bodysize = 0;
            } else
                pkt_body[pkt_bodysize++] = v;
            break;
        case PKT_WAIT_ACK:
            if (pkt_valid == 0) {
                // Packet processing seems to be finished, continue monitoring
                pkt_state = PKT_WAIT_HDR;
                pkt_id++;
            }
            break;
        }
    }
    enable_rxtx();
}

/* ***** Serial output task **** */

typedef enum {OUTPUT_INIT, OUTPUT_RUN} output_st_t;
output_st_t output_st = OUTPUT_INIT;
/* Output task function */
void output_task() {
    switch (output_st) {
    case OUTPUT_INIT:
        // Initial state just outputs an informative message

        output_st = OUTPUT_RUN;
        break;
    case OUTPUT_RUN:
        // The output task stays in this state forever after initialization
        disable_rxtx();
        // Check if there is any buffered output or ongoing transmission
        if (!buf_isempty(OUTBUF)&& TXSTA1bits.TXEN == 0) {
            // If transmission is already ongoing, do nothing,
            // the ISR will send the next char. Otherwise, send the
            // first char and enable transmission
            TXREG1 = buf_pop(OUTBUF);
            TXSTA1bits.TXEN = 1;

        }
        enable_rxtx();
        break;
    }
}

void init_park(){ //park initializer, set the car_count_floor to 10 represents the empty slots in that floor
    for(int i = 0; i < 4; i++) {
        thepark.car_count_floor[i] =10;
        for(int j = 1; j <= 10; j++) {
            thepark.floor[i][j] = 0; // every slot in the park is initialized to 0

        }

    }
}

int get_empty_slot() { // empty slot function, returns a 3 digit number abc where a represents floor in digits and bc represents empty place in that floor
    for(int i = 0; i < 4; i++) {
        for(int j = 1; j <= 10; j++) {
            if(thepark.floor[i][j] == 0) {

                return i*100 + j;

            }
        }
    }
    return -1;
}

char floor_converter(int a){ //if a is a letter we return digit, and vice versa
    if(a >= 'A'){
        return a;
    }
    return 'A' + a;
}

void set_message_prk(struct car thecar, char message[16]){ // Park message setting function is called for every PRK instruction
    thepark.empty_space--; //It is added to send EMP message
    thepark.car_count_floor[thecar.floor]--;
    empty_space--; // the general empty place is decreased, which starts from 40 and gets lower.
    if(thecar.floor == 'A'){ //decrease the floor empty place
        empty_spaceA--;
    }
    else if(thecar.floor == 'B'){ //decrease the floor empty place
        empty_spaceB--;
    }
    else if(thecar.floor == 'C'){ //decrease the floor empty place
        empty_spaceC--;
    }
    else if(thecar.floor == 'D'){ //decrease the floor empty place
        empty_spaceD--;
    }
    if(thecar.plate_number < 100 && thecar.plate_number >=10) { //since we use integers not chars we check for every combination of 1 digit plates to 1 digit rows.
                if(thecar.row < 10){
                sprintf(message, "$SPC0%d%c0%d#\0", thecar.plate_number, thecar.floor, thecar.row); // 2 digit plate must have a 0 attached and 1 digit row has a 0 attached
                }
                else{
                    sprintf(message, "$SPC0%d%c%d#\0", thecar.plate_number, thecar.floor, thecar.row);// 2 digit plate must have a 0 attached and 2 digit row has no 0 attached
                }
            }
            else if(thecar.plate_number < 10) {
                if(thecar.row < 10){
                sprintf(message, "$SPC00%d%c0%d#\0", thecar.plate_number, thecar.floor, thecar.row); // 1 digit plate must have two 0's attached and 1 digit row has a 0 attached
                }
                else{
                    sprintf(message, "$SPC00%d%c%d#\0", thecar.plate_number, thecar.floor, thecar.row); // 1 digit plate must have two 0's attached and 2 digit row has no 0 attached
                }
            }
            else{
                if(thecar.row < 10){
                sprintf(message, "$SPC%d%c0%d#\0", thecar.plate_number, thecar.floor, thecar.row); // 3 digit plate must have no 0 attached and 1 digit row has a 0 attached
                }
                else{
                    sprintf(message, "$SPC%d%c%d#\0", thecar.plate_number, thecar.floor, thecar.row); // 3 digit plate must have no 0 attached and 2 digit row has no 0 attached
                }
            }
}
void set_message_sub(struct car thecar, char message[16]){
    thepark.empty_space--;    //decrese total empty space
    total_fee+=50; //one time fee for a subscribe
    units = total_fee % 10; //conversions
    tens = (total_fee / 10) % 10;
    hundreds = (total_fee / 100)%10;
    thousand = (total_fee / 1000) % 10;
    if(thecar.plate_number < 100 && thecar.plate_number >=10) { //again manual digit checking for appropriate message parsing

                sprintf(message, "$RES0%d50#\0", thecar.plate_number);

            }
            else if(thecar.plate_number < 10) {
                sprintf(message, "$RES00%d50#\0", thecar.plate_number);
            }
            else{
                sprintf(message, "$RES%d50#\0", thecar.plate_number);
            }
}
void set_message_nonsub(struct car thecar, char message[16]){ // a spesific sub message parser
    //thepark.empty_space++;    //It is added to send EMP message
    units = total_fee % 10;
    tens = (total_fee / 10) % 10;
    hundreds = (total_fee / 100)%10;
    thousand = (total_fee / 1000) % 10;
    if(thecar.plate_number < 100 && thecar.plate_number >=10) { // manual digit checking for appropriate message parsing

                sprintf(message, "$RES0%d00#\0", thecar.plate_number);

            }
            else if(thecar.plate_number < 10) {
                sprintf(message, "$RES00%d00#\0", thecar.plate_number);
            }
            else{
                sprintf(message, "$RES%d00#\0", thecar.plate_number);
            }
}
void set_message_fee(struct car thecar, char message[16]){ // fee calculator and fee message parser, stores the message in message[] string
    thepark.empty_space++;    //total empty space is increased since a car leaves

    //Done: fee controls are added
    thepark.car_count_floor[thecar.floor]++;
    empty_space++;
    if(thecar.floor == 'A'){ // Empty space is increased for indicated level
        empty_spaceA++;
    }
    else if(thecar.floor == 'B'){
        empty_spaceB++;
    }
    else if(thecar.floor == 'C'){
        empty_spaceC++;
    }
    else if(thecar.floor == 'D'){
        empty_spaceD++;
    }
    int fee = ((current_time-thecar.time)/50) + 1; // fee calculator, since our time variables increase every 5ms, the result is divided by 50 instead of 250

    if(thecar.sub == 1){ //if a car is subscribed no fee.
        fee = 0;
    }
    total_fee+=fee;

    units = total_fee % 10;
    tens = (total_fee / 10) % 10;
    hundreds = (total_fee / 100)%10;
    thousand = (total_fee / 1000) % 10;
    if(thecar.plate_number < 100 && thecar.plate_number >=10) { //manual digit checking to check if additional 0's are needed for correct message output
        if(fee<10){
            sprintf(message, "$FEE0%d00%d#\0", thecar.plate_number, fee); // 2 digit plate must have a 0 attached and 1 digit fee has 2 0's attached
        }
        else if(fee<100){
            sprintf(message, "$FEE0%d0%d#\0", thecar.plate_number, fee); // 2 digit plate must have a 0 attached and 2 digit fee has one 0 attached
        }
        else{
            sprintf(message, "$FEE0%d%d#\0", thecar.plate_number, fee); // 2 digit plate must have a 0 attached and 3 digit fee has no 0 attached
        }
    }
    else if(thecar.plate_number < 10) {
        if(fee<10){
            sprintf(message, "$FEE00%d00%d#\0", thecar.plate_number, fee); // 1 digit plate must have two 0 attached and 1 digit fee has 2 0's attached
        }
        else if(fee<100){
            sprintf(message, "$FEE00%d0%d#\0", thecar.plate_number, fee); // 1 digit plate must have two 0 attached and 2 digit fee has one 0  attached
        }
        else{
            sprintf(message, "$FEE00%d%d#\0", thecar.plate_number, fee); // 1 digit plate must have two 0 attached and 3 digit fee has no 0's attached
        }
    }
    else{
        if(fee<10){
            sprintf(message, "$FEE%d00%d#\0", thecar.plate_number, fee); // 3 digit plate must have no 0 attached and 1 digit fee has 2 0's attached
        }
        else if(fee<100){
            sprintf(message, "$FEE%d0%d#\0", thecar.plate_number, fee); // 3 digit plate must have no 0 attached and 2 digit fee has 1 0 attached
        }
        else{
            sprintf(message, "$FEE%d%d#\0", thecar.plate_number, fee); // 3 digit plate must have no 0 attached and 3 digit fee has no 0's attached
        }
    }
}
void push_car(int plate_number) { //pushes car into queue
    // Check if queue is full
    if (car_queue_count >= 16) {
        car_queue_full = 1;
        return;
    }

    // Add the new car to the end of the queue
    car_queue[car_queue_count] = plate_number;
    car_queue_count++;

    // Update queue states
    car_queue_empty = 0;

}

int pop_car() { //Pop's a car from the queue
    if (car_queue_count == 0) {
        car_queue_empty = 1;
        return -1;
    }

    // Get the first element (oldest one in the queue)
    int plate_number = car_queue[0];

    // Shift all elements one position to the left
    for (int i = 0; i < 15; i++) {
        car_queue[i] = car_queue[i + 1];
    }

    // Clear the last position and update counters
    car_queue[15] = -1;
    car_queue_count--;
    car_queue_full = 0;

    // Update empty state
    if (car_queue_count == 0) {
        car_queue_empty = 1;
    }

    return plate_number;
}

int is_start = 0;
int is_end =0;

void park_task() {
    if(pkt_valid == 0) { //if invalid packet received return without action
        return;
    }
    else{
        if(strncmp(pkt_body, "GO", 2) == 0){ //comparison if our received message contains GO

            INTCONbits.TMR0IE = 1;  // when go enable TMR0 interrupt
            is_start = 1;

            pkt_valid = 0;
            return;
        }
        else if(strncmp(pkt_body, "END", 3) == 0){ //when end do nothing but set pkt_valid to 0 and return
            
            //INTCONbits.GIE = 0;
            //LATH=0x00;
            is_end=1;
            

            pkt_valid = 0;
            return;
        }
        else if(strncmp(pkt_body, "PRK", 3) == 0) { // if our packet is a park task we start parking process


            int empty_slot = get_empty_slot(); // the get_empty_slot function returns a 3 digit integer to represent parking slot, -1 if not available
            int plate_number = (pkt_body[3]- '0') * 100 + (pkt_body[4]- '0')*10 + (pkt_body[5]-'0'); // we get the plate out of the pkt_body and store as integer for simplicity
            char message[16]; //char array used to parse the message to sent
            for(int i=0;i<car_count;i++){ //we store our parked cars in the thepark struct as thepark.cars, this is for checking if the plate number belongs to an subscribed car
                if(thepark.cars[i].plate_number == plate_number && thepark.cars[i].sub ==1){ //check for sub'd or not


                    thepark.cars[i].floor =floor_converter(thepark.cars[i].floor); //simple function to convert digits 0..3 to A..D
                    set_message_prk(thepark.cars[i], message); // function call stores the SPC... message into message variable
                    thepark.cars[i].floor =floor_converter(thepark.cars[i].floor); //convert again to not lose if needed further in time
                    message_queue_enqueue(message); //we enqueue our message into our message queue
                    //put_message_to_array(message);
                    //output_str(message);
                    pkt_valid = 0; //set paket valid to 0 and return
                    return;
                }
            }
            if(empty_slot== -1){ //if the get_empty_slot func returns -1 it means there are no empty places
                push_car(plate_number); //pushes the car plate that wants to park to a car queue
                pkt_valid=0; //set paket valid to 0 and return
                return;
            }

            //DONE: it is moved to above
            /*
            if(empty_slot== -1){
                push_car(plate_number);
                pkt_valid=0;
                return;
            }
            */

            struct car thecar; //create a new car struct
            thecar.time = current_time; //store the current time for fee calculation into car objects time attribute
            thecar.plate_number = plate_number;
            thecar.sub =0;
            thecar.floor = empty_slot/100; //since our returned value is a 3 digit number, first digit represents the floor and is taken by dividing to 100
            thecar.row = empty_slot %100; // modulo 100 gives us the empty place to park on the floor


            //

            thepark.floor[thecar.floor][thecar.row] =1; // we set the place that we parked as 1 indicating it's full.

            thepark.cars[car_count] = thecar; //we store a parked car in our thepark.cars struct array with it's corresponding information for further use
            thepark.cars[car_count].floor = thecar.floor;
            thepark.cars[car_count].row = thecar.row;
            thepark.cars[car_count].time = thecar.time;
            thepark.cars[car_count].plate_number = thecar.plate_number;
            thepark.cars[car_count].sub =0;
            thecar.floor = floor_converter(thecar.floor); //same converter as explained above
            car_count++; // increment car_count so that no all cars are distinguished and don't overwrite each other.
            set_message_prk(thecar, message); //we store the parking message for a non-sub'd car in message variable
            thecar.floor =floor_converter(thecar.floor);
            message_queue_enqueue(message); //we enqueue our message into our message queue
            //put_message_to_array(message);
            //output_str(message);
            thecar.floor =floor_converter(thecar.floor); //convert back for safety

            pkt_valid = 0;
            return;
        }

        else if(strncmp(pkt_body, "EXT", 3) == 0) { //check if our pkt body is an exit instruction
            //TODO: decide when EXT is successful and start to hold timer
            struct car somecar; //create a car struct to compare our received plate number to those inside our park.cars[] struct array
            char message[16];

            somecar.plate_number = (pkt_body[3]- '0') * 100 + (pkt_body[4]- '0')*10 + (pkt_body[5]-'0'); //we get the plate number that exits
            for(int i=0;i<car_count;i++){
                if(thepark.cars[i].plate_number == somecar.plate_number && thepark.cars[i].sub ==1){ //check if exiting car is a subbed one, important for fee calc


                    thepark.cars[i].floor =floor_converter(thepark.cars[i].floor); //convert
                    set_message_fee(thepark.cars[i], message); // stores the message for fee into message string
                    thepark.cars[i].floor =floor_converter(thepark.cars[i].floor); //convert back
                     message_queue_enqueue(message); //enqueues our message
                    //put_message_to_array(message);
                    //output_str(message);
                    pkt_valid = 0;
                    return;
                }
                else if(thepark.cars[i].plate_number == somecar.plate_number){ //this check is for parked but unsubbed cars
                    somecar.floor = thepark.cars[i].floor; //we set the floor and row of our somecar object to the one that is parked
                    somecar.row = thepark.cars[i].row;

                    thepark.floor[somecar.floor][somecar.row] = 0; //we set the place of parking to 0 to indicate it got empty

                    thepark.cars[i].floor = floor_converter(thepark.cars[i].floor); //convert

                    set_message_fee(thepark.cars[i], message); //sends the parked car struct to the set_message_fee function for fee calc and message storing
                    thepark.cars[i].floor = floor_converter(thepark.cars[i].floor); //convert back

                    thepark.cars[i].plate_number =-1; //an exiting car is not deleted to save time, instead it's plate num is set to -1 so that it does not get mixed up. here we prefer time over memory
                    message_queue_enqueue(message); //enqueue our fee message
                    //put_message_to_array(message);
                    //output_str(message);
                }
                else{
                        //nothing
                }
            }
            if(car_queue_count > 0){ //if a car has exited and there is a car in queue, we get inside here.
                int plate_number = pop_car(); //we pop the first car that's waiting in the queue
                struct car newcar; //create a new car struct since our queue was only storing plate numbers and a car struct has not been created before for this car
                newcar.plate_number = plate_number; //set the corresponding attributes to those we have stored
                newcar.floor = somecar.floor; //the floor and row is the same as the one that has just left.
                newcar.row = somecar.row;
                newcar.time = current_time; //
                thepark.floor[newcar.floor][newcar.row] = 1; // corresponding floor and row is set to 1 indicating it is occupied again


                thepark.cars[car_count] = newcar; //we add our new car to the thepark.cars[] struct array for further use

                car_count++;
                newcar.floor = floor_converter(newcar.floor);
                set_message_prk(newcar, message); //store our park message into message string
                newcar.floor = floor_converter(newcar.floor);
                message_queue_enqueue(message); //enqueue the message string
                //put_message_to_array(message);
                //output_str(message);

            }
            else{

            }
            pkt_valid = 0;
            return;

        }
        else if(strncmp(pkt_body, "SUB", 3) == 0) { //if our packet body is SUB we get in here

            int plate_number = (pkt_body[3]- '0') * 100 + (pkt_body[4]- '0')*10 + (pkt_body[5]-'0'); //take the plate num out of the body
            int floor = pkt_body[6] - 65; //since in sub we get A B C or D as floor, we simply convert to integer since that was our attribute's type
            int row = (pkt_body[7] - '0')*10 + (pkt_body[8] - '0'); // again convert char to 2digit integer
            struct car thecar; //create new car struct that is going to sub
            char message[16];
            thecar.plate_number = plate_number;//set the attributes to corresponding values
            thecar.floor = floor;
            thecar.row = row;

            if(thepark.floor[thecar.floor][thecar.row] != 0){ //if wants to sub into a non-empty place we get in here

                set_message_nonsub(thecar, message); //we call the set_message_nonsub fuction that is only called for unsuccesfull sub messages
                message_queue_enqueue(message); //enqueue our message
                //put_message_to_array(message);
                //output_str(message);
                pkt_valid = 0;
                return;
            }
            thecar.time = -1; //since there will be no fee calculation so the time is set to a number that can be distinguished if needed
            thepark.floor[thecar.floor][thecar.row] = 2; //again, places that have a car subscribed have a value of 2 instead of 1

            thepark.cars[car_count].plate_number = thecar.plate_number; //set the corresponding attributes to their values
            thepark.cars[car_count].floor = thecar.floor;
            thepark.cars[car_count].row = thecar.row;
            thepark.cars[car_count].time = thecar.time;
            thepark.cars[car_count].sub =1; //this is important we use it when we check if an exiting car is subbed or not.
            car_count++;

            set_message_sub(thecar, message);//store the sub message into our message string
            message_queue_enqueue(message);//enqueue our message string
            //put_message_to_array(message);
            //output_str(message);

            pkt_valid =0;
            return;

        }
        else{
            pkt_valid =0;
            return;
        }
    }
}
void main(void) {
    thepark.empty_space = 40; //thepark struct empty place set to 40, first thing that is done to be sure.

    /*
    TRISH=0x10;
    TRISJ =0x00;
    */
    //initially set all of them 0x00, TRISH will be set to 0x10 in init_interrupts
    LATJ = 0x00;
    LATH = 0x00;
    TRISJ = 0x00;
    TRISH = 0x00;
    //TRISD = 0x00;
    //LATD = 0x00;

    while(buf_isempty(INBUF) ==0 || buf_isempty(OUTBUF) ==0){ //this was done to avoid the EMP message burst at the beginning that was left over from previous runs,happened when ctrl-c was used.
        buf_pop(INBUF);//we kept it for clarity
        buf_pop(OUTBUF);
    }
    init_ports();
    init_serial();
    init_interrupts(); //timer0 is set here
    start_system();
    init_park();//our one and only park struct initialization function
    messagequeueinitialize();//initialize message queue
    ADCON0bits.GO_nDONE = 1;

     while(1) {
         
        packet_task(); //packet task

        park_task(); //main parking algorithm as explained above
   
        if(is_start){

            if(randomassflag ==1){

                emptymes();
                randomassflag =0;
            }
            //writing seven segment stuff

            if(rb4_pressed_to_show_empty_places){ //check if rb4 is pressed 

                //if (adc_ready) {
                    adc_ready = 0;
                    if(adc_value<256){
                        if(unit_j==0)
                            write_to_segment(empty_spaceA%10, 0); //write the first digit of empty space of floor A
                        else if(unit_j==1)
                            write_to_segment(empty_spaceA/10, 1);//write the second digit of empty space of floor A

                    }
                    else if(adc_value<512){
                        if(unit_j==0)
                            write_to_segment(empty_spaceB%10, 0);//write the first digit of empty space of floor B
                        else if(unit_j==1)
                            write_to_segment(empty_spaceB/10, 1);//write the second digit of empty space of floor B

                    }
                    else if(adc_value<768){
                        if(unit_j==0)
                            write_to_segment(empty_spaceC%10, 0);//write the first digit of empty space of floor C
                        else if(unit_j==1)
                            write_to_segment(empty_spaceC/10, 1);//write the second digit of empty space of floor C

                    }
                    else if(adc_value<=1023){
                        if(unit_j==0)
                            write_to_segment(empty_spaceD%10, 0);//write the first digit of empty space of floor D
                        else if(unit_j==1)
                            write_to_segment(empty_spaceD/10, 1);//write the second digit of empty space of floor D

                    }

                //}

                ADCON0bits.GO_nDONE = 1; //when ADC value is read, it will automatically set to 0, so make it 1
            }
            else if (rb4_pressed_to_show_fee){



                    if(unit_i == 0){
                        write_to_segment(units, 0); //write the first digit
                    }
                    else if(unit_i == 1){
                        write_to_segment(tens, 1);//write the second digit
                    }
                    else if(unit_i == 2){
                        write_to_segment(hundreds, 2);//write the third digit
                    }
                    else if(unit_i == 3){
                        write_to_segment(thousand, 3);//write the fourth digit
                    }
            }
            
        }
        
        output_task();
       
    }
    //INTCONbits.GIE = 0;
    
    
    return;
}