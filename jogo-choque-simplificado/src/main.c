#include "stm32f1xx.h"

// ============================================================================
// JOGO DO CHOQUE - Steady Hand Game
// ============================================================================
// Hardware:
//   PA0, PA1 - Buzzer (PWM)
//   PA2      - Saída do choque (ativa quando encosta)
//   PA3      - Sensor de toque (argola no fio) - INPUT com pull-up
//   PA4      - Botão de vitória (fim do percurso) - INPUT com pull-up
//   PA5      - LED de vida 1
//   PA6      - LED de vida 2
//   PA7      - LED de vida 3
// ============================================================================

// Variáveis globais
volatile unsigned int msCounter = 0;
volatile bool inUp = false;
volatile uint8_t vidas = 3;
volatile bool jogoAtivo = true;
volatile bool tocando = false;

// Debounce
volatile uint32_t ultimoToque = 0;
#define DEBOUNCE_MS 300

// ============================================================================
// NOTAS MUSICAIS
// ============================================================================

// 3ª oitava
#define NOTE_3DO 1046
#define NOTE_3RE 1174
#define NOTE_3MI 1318
#define NOTE_3FA 1396
#define NOTE_3SO 1568
#define NOTE_3LA 1720
#define NOTE_3SI 1975

// 4ª oitava
#define NOTE_4DO 2093
#define NOTE_4RE 2349
#define NOTE_4MI 2637
#define NOTE_4FA 2793
#define NOTE_4SO 3136
#define NOTE_4LA 3440
#define NOTE_4SI 3951

// 2ª oitava (para música de derrota)
#define NOTE_2DO 523
#define NOTE_2RE 587
#define NOTE_2MI 659
#define NOTE_2FA 698
#define NOTE_2SO 784

#define WAIT 40

// ============================================================================
// PINOS
// ============================================================================
#define PIN_BUZZER_1    GPIO_PIN_0
#define PIN_BUZZER_2    GPIO_PIN_1
#define PIN_CHOQUE      GPIO_PIN_2
#define PIN_SENSOR      GPIO_PIN_3
#define PIN_BTN_FIM     GPIO_PIN_4
#define PIN_LED_VIDA1   GPIO_PIN_5
#define PIN_LED_VIDA2   GPIO_PIN_6
#define PIN_LED_VIDA3   GPIO_PIN_7

// ============================================================================
// FUNÇÕES DE HARDWARE
// ============================================================================

void initHardware(void) {
    // Habilita clock do GPIOA e funções alternativas
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN | RCC_APB1ENR_TIM2EN;
    
    // Configura PA0, PA1 como saída push-pull (buzzer)
    GPIOA->CRL &= ~(GPIO_CRL_CNF0 | GPIO_CRL_CNF1);
    GPIOA->CRL |= GPIO_CRL_MODE0_1 | GPIO_CRL_MODE1_1; // 2MHz output
    
    // Configura PA2 como saída push-pull (choque)
    GPIOA->CRL &= ~GPIO_CRL_CNF2;
    GPIOA->CRL |= GPIO_CRL_MODE2_1;
    
    // Configura PA3, PA4 como entrada com pull-up (sensor e botão)
    GPIOA->CRL &= ~(GPIO_CRL_MODE3 | GPIO_CRL_MODE4);
    GPIOA->CRL |= GPIO_CRL_CNF3_1 | GPIO_CRL_CNF4_1; // Input pull-up/pull-down
    GPIOA->ODR |= GPIO_ODR_ODR3 | GPIO_ODR_ODR4;     // Pull-up ativado
    
    // Configura PA5, PA6, PA7 como saída push-pull (LEDs de vida)
    GPIOA->CRL &= ~(GPIO_CRL_CNF5 | GPIO_CRL_CNF6 | GPIO_CRL_CNF7);
    GPIOA->CRL |= GPIO_CRL_MODE5_1 | GPIO_CRL_MODE6_1 | GPIO_CRL_MODE7_1;
    
    // Timer 2 para delay (1ms)
    TIM2->PSC = 72000000 / 10000 - 1;
    TIM2->ARR = 10;
    TIM2->DIER |= TIM_DIER_UIE;
    TIM2->CR1 |= TIM_CR1_CEN;
    NVIC_EnableIRQ(TIM2_IRQn);
    
    // Choque desligado inicialmente
    GPIOA->BRR = PIN_CHOQUE;
    
    // LEDs de vida acesos (3 vidas)
    GPIOA->BSRR = PIN_LED_VIDA1 | PIN_LED_VIDA2 | PIN_LED_VIDA3;
}

// ============================================================================
// HANDLERS DE INTERRUPÇÃO
// ============================================================================

void TIM2_IRQHandler(void) {
    TIM2->SR &= ~TIM_SR_UIF;
    msCounter++;
}

void TIM3_IRQHandler(void) {
    if (inUp) {
        GPIOA->BRR = PIN_BUZZER_1 | PIN_BUZZER_2;
    } else {
        GPIOA->BSRR = PIN_BUZZER_1 | PIN_BUZZER_2;
    }
    inUp = !inUp;
    TIM3->SR &= ~TIM_SR_UIF;
}

// ============================================================================
// FUNÇÕES DE ÁUDIO
// ============================================================================

void playFreq(unsigned int freq) {
    if (freq == 0) {
        NVIC_DisableIRQ(TIM3_IRQn);
        TIM3->CR1 &= ~TIM_CR1_CEN;
        inUp = false;
        GPIOA->BRR = PIN_BUZZER_1 | PIN_BUZZER_2;
        tocando = false;
        return;
    }
    
    TIM3->PSC = 72000000 / (freq * 72) - 1;
    TIM3->ARR = 72;
    TIM3->DIER |= TIM_DIER_UIE;
    TIM3->CR1 |= TIM_CR1_CEN;
    NVIC_EnableIRQ(TIM3_IRQn);
    tocando = true;
}

void delay(unsigned int ms) {
    uint32_t target = msCounter + ms;
    while (msCounter < target);
}

// ============================================================================
// FUNÇÕES DO CHOQUE
// ============================================================================

void ativarChoque(void) {
    GPIOA->BSRR = PIN_CHOQUE;
}

void desativarChoque(void) {
    GPIOA->BRR = PIN_CHOQUE;
}

// ============================================================================
// FUNÇÕES DOS LEDs DE VIDA
// ============================================================================

void atualizarLEDsVida(void) {
    // Apaga todos
    GPIOA->BRR = PIN_LED_VIDA1 | PIN_LED_VIDA2 | PIN_LED_VIDA3;
    
    // Acende conforme vidas restantes
    if (vidas >= 1) GPIOA->BSRR = PIN_LED_VIDA1;
    if (vidas >= 2) GPIOA->BSRR = PIN_LED_VIDA2;
    if (vidas >= 3) GPIOA->BSRR = PIN_LED_VIDA3;
}

// ============================================================================
// LEITURA DE SENSORES
// ============================================================================

bool sensorTocou(void) {
    // Retorna true se argola encostou no fio (pino vai para LOW)
    return !(GPIOA->IDR & PIN_SENSOR);
}

bool botaoFimPressionado(void) {
    // Retorna true se botão de fim pressionado (pino vai para LOW)
    return !(GPIOA->IDR & PIN_BTN_FIM);
}

// ============================================================================
// MÚSICAS
// ============================================================================

void somToque(void) {
    // Som curto quando encosta (bip de erro)
    playFreq(1000);
    delay(100);
    playFreq(500);
    delay(100);
    playFreq(0);
}

void musicaDerrota(void) {
    // Música triste de game over
    playFreq(NOTE_2SO);
    delay(WAIT * 4);
    playFreq(0);
    delay(WAIT * 2);
    
    playFreq(NOTE_2FA);
    delay(WAIT * 4);
    playFreq(0);
    delay(WAIT * 2);
    
    playFreq(NOTE_2MI);
    delay(WAIT * 4);
    playFreq(0);
    delay(WAIT * 2);
    
    playFreq(NOTE_2RE);
    delay(WAIT * 4);
    playFreq(0);
    delay(WAIT * 2);
    
    playFreq(NOTE_2DO);
    delay(WAIT * 8);
    playFreq(0);
    delay(WAIT * 4);
    
    // Som dramático final
    playFreq(NOTE_2DO);
    delay(WAIT * 2);
    playFreq(0);
    delay(WAIT * 1);
    playFreq(NOTE_2DO);
    delay(WAIT * 2);
    playFreq(0);
    delay(WAIT * 1);
    playFreq(NOTE_2DO);
    delay(WAIT * 8);
    playFreq(0);
}

void musicaVitoria(void) {
    // Tema do Super Mario Bros - Vitória!
    playFreq(NOTE_4MI);
    delay(WAIT * 3);
    playFreq(0);
    delay(WAIT * 1);
    
    playFreq(NOTE_4MI);
    delay(WAIT * 3);
    playFreq(0);
    delay(WAIT * 5);
    
    playFreq(NOTE_4MI);
    delay(WAIT * 7);
    playFreq(0);
    delay(WAIT * 5);
    
    playFreq(NOTE_4DO);
    delay(WAIT * 3);
    playFreq(0);
    delay(WAIT * 1);
    
    playFreq(NOTE_4MI);
    delay(WAIT * 3);
    playFreq(0);
    delay(WAIT * 1);
    
    playFreq(NOTE_4SO);
    delay(WAIT * 3);
    playFreq(0);
    delay(WAIT * 13);
    
    playFreq(NOTE_3SO);
    delay(WAIT * 7);
    playFreq(0);
    delay(WAIT * 9);
    
    // Parte 2 (repete 2x)
    for (int i = 0; i < 2; i++) {
        playFreq(NOTE_4DO);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 9);
        
        playFreq(NOTE_3SO);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 9);
        
        playFreq(NOTE_3MI);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 9);
        
        playFreq(NOTE_3LA);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 5);
        
        playFreq(NOTE_3SI);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 5);
        
        playFreq(NOTE_3SI);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 1);
        
        playFreq(NOTE_3LA);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 5);
        
        playFreq(NOTE_3SO);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 1);
        
        playFreq(NOTE_4MI);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 1);
        
        playFreq(NOTE_4SO);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 1);
        
        playFreq(NOTE_4LA);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 5);
        
        playFreq(NOTE_4FA);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 5);
        
        playFreq(NOTE_4SO);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 5);
        
        playFreq(NOTE_4MI);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 5);
        
        playFreq(NOTE_4DO);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 1);
        
        playFreq(NOTE_4RE);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 1);
        
        playFreq(NOTE_3SI);
        delay(WAIT * 3);
        playFreq(0);
        delay(WAIT * 13);
    }
}

// ============================================================================
// LÓGICA DO JOGO
// ============================================================================

void processarToque(void) {
    // Debounce - ignora toques muito próximos
    if ((msCounter - ultimoToque) < DEBOUNCE_MS) {
        return;
    }
    ultimoToque = msCounter;
    
    // Ativa choque
    ativarChoque();
    
    // Som de erro
    somToque();
    
    // Desativa choque após o som
    desativarChoque();
    
    // Perde uma vida
    vidas--;
    atualizarLEDsVida();
    
    // Verifica game over
    if (vidas == 0) {
        jogoAtivo = false;
        delay(500);
        musicaDerrota();
    }
}

void reiniciarJogo(void) {
    vidas = 3;
    jogoAtivo = true;
    atualizarLEDsVida();
    delay(1000);
}

// ============================================================================
// MAIN
// ============================================================================

int main(void) {
    initHardware();
    atualizarLEDsVida();
    
    // Pequeno delay inicial
    delay(500);
    
    // Bip de início
    playFreq(1000);
    delay(100);
    playFreq(0);
    delay(100);
    playFreq(1500);
    delay(100);
    playFreq(0);
    
    while (1) {
        if (jogoAtivo) {
            // Verifica se encostou no fio
            if (sensorTocou()) {
                processarToque();
            }
            
            // Verifica se chegou ao final (vitória!)
            if (botaoFimPressionado() && jogoAtivo) {
                jogoAtivo = false;
                delay(200);
                musicaVitoria();
                
                // Aguarda soltar o botão e reinicia
                while (botaoFimPressionado());
                delay(500);
                reiniciarJogo();
            }
        } else {
            // Game over - aguarda qualquer interação para reiniciar
            if (botaoFimPressionado() || sensorTocou()) {
                while (botaoFimPressionado() || sensorTocou());
                delay(300);
                reiniciarJogo();
            }
        }
        
        // Pequeno delay para não sobrecarregar o loop
        delay(10);
    }
}
