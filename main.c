//=====================================================================
// TM4C123G Timer0A PWM for DC motor Speed Control
// Frequency: 50kHz, Duty cycle adjustable with buttons (PF4/PF0)
// PB6 (T0CCP0) = PWM output
// SW1 (PF4) -> +5% duty, SW2 (PF0) -> -5% duty
//=====================================================================

#include "tm4c123gh6pm.h"
#include <stdint.h>

#define SYSCLK          16000000.0     // default internal clock
#define PWM_FREQUENCY   50000.0        // 50kHz
#define DUTY_STEP       0.05           // 5% change per button press

volatile float duty = 0.5;             // start with 50% duty

void delayMs(int n);
void PortF_Init(void);
void Timer0A_PWM_Init(void);
void Update_PWM_Duty(void);

//=====================================================================
// MAIN
//=====================================================================
int main(void) 
{
    PortF_Init();
    Timer0A_PWM_Init();

    while (1) {
        // SW1 (PF4) pressed -> increase duty
        if ((GPIO_PORTF_DATA_R & 0x10) == 0) 
        {
            if (duty < 0.95) duty += DUTY_STEP;
            Update_PWM_Duty();
            delayMs(200); // simple debounce
        }

        // SW2 (PF0) pressed -> decrease duty
        if ((GPIO_PORTF_DATA_R & 0x01) == 0) 
        {
            if (duty > 0.05) duty -= DUTY_STEP;
            Update_PWM_Duty();
            delayMs(200); // debounce
        }
    }
}

//=====================================================================
// Initialize Port F for buttons PF4 (SW1) and PF0 (SW2)
//=====================================================================
void PortF_Init(void) 
{
    SYSCTL_RCGCGPIO_R |= 0x20;         // Enable clock to Port F
    while ((SYSCTL_PRGPIO_R & 0x20) == 0); // Wait till Port F clock is Ready

    GPIO_PORTF_LOCK_R = 0x4C4F434B;    // Unlock PF0
    GPIO_PORTF_CR_R |= 0x11;           // Ready For Commit PF0, PF4

    GPIO_PORTF_DIR_R &= ~0x11;         // Set Direction for PF0, PF4 as inputs
    GPIO_PORTF_DEN_R |= 0x11;          // Enable digital function
    GPIO_PORTF_PUR_R |= 0x11;          // Enable pull-up resistors



    // 1. Enable clock to GPIO Port A
    SYSCTL_RCGCGPIO_R |= (1 << 0);
    while ((SYSCTL_PRGPIO_R & (1 << 0)) == 0); // Wait for Port A ready

    // 2. Set PA3 and PA4 as outputs
    GPIO_PORTA_DIR_R |= (1 << 3) | (1 << 4);

    // 3. Enable digital function for PA3 and PA4
    GPIO_PORTA_DEN_R |= (1 << 3) | (1 << 4);

    // 4. Make sure pins are driven low (OFF) initially
    GPIO_PORTA_DATA_R &= ~((1 << 3) | (1 << 4));
    
    GPIO_PORTA_DATA_R |= 0x10;               // MAKE PA4 HIGH, PA3 LOW for Forwad Rotation of DC Motor
}



//=====================================================================
// Timer0A configured in PWM mode -> Output on PB6 (T0CCP0)
//=====================================================================
void Timer0A_PWM_Init(void) 
{
    SYSCTL_RCGCTIMER_R |= 0x01;        // Enable clock to Timer0
    SYSCTL_RCGCGPIO_R  |= 0x02;        // Enable clock to Port B
    while ((SYSCTL_PRGPIO_R & 0x02) == 0); // Wait for it to be Ready

    // Configure PB6 as T0CCP0 Or Timer0 Channel A
    GPIO_PORTB_AFSEL_R |= 0x40;        // PB6 pin alternate function
    GPIO_PORTB_PCTL_R &= ~0x0F000000;  // FIRST MAKE 4 Bits of PCTL at Pin position of PB6 as 0000
    // Make PB6 = T0CCP0 = GPTM Timer0 Channel A by adding 0111 or 0x7 at PB6 Position OR (0x7<<24)
    GPIO_PORTB_PCTL_R |=  0x07000000;  
    GPIO_PORTB_DEN_R |= 0x40;          // Digital enable PB6
    GPIO_PORTB_DIR_R |= 0x40;          // PB6 as Output

    // Configure Timer0A
    TIMER0_CTL_R &= ~0x01;             // Disable Timer0 Channel A during setup
    TIMER0_CFG_R = 0x04;               // 16-bit timer mode for Binary 100
    TIMER0_TAMR_R = 0x0A;              // 4th Count Down, 3rd PWM mode, 2th Edge Count,10 periodic, toggle on match

    uint32_t period = (SYSCLK / PWM_FREQUENCY) - 1;
    TIMER0_TAILR_R = period;           // Set period by Int Load Register

    TIMER0_TAMATCHR_R = period * (1.0 - duty);  // Set initial duty

    TIMER0_CTL_R |= 0x01;              // Enable Timer0A
}

//=====================================================================
// Update duty cycle dynamically
//=====================================================================
void Update_PWM_Duty(void) 
{
    uint32_t period = (SYSCLK / PWM_FREQUENCY) - 1;
    TIMER0_TAMATCHR_R = (uint32_t)(period * (1.0 - duty));
}

//=====================================================================
// Simple delay in milliseconds (blocking)
//=====================================================================
void delayMs(int n) 
{
    volatile int i, j;
    for (i = 0; i < n; i++)
        for (j = 0; j < 2666; j++) {}  // Approx 1ms delay @16MHz
}
