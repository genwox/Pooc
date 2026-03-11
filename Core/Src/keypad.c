/*
 * keypad.c
 *
 *  Created on: Mar 2026
 *      Author: pyrog
 */

#include "keypad.h"

/* ─── Carte des touches ──────────────────────────────────────────────────── */
static const char keymap[KEYPAD_ROWS][KEYPAD_COLS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

/* ─── Délai logiciel anti-rebond ─────────────────────────────────────────── *
 *   ~2 ms à 16 MHz : 16 000 000 / 1000 * 2 / ~4 cycles/iter ≈ 8 000 iter   */
static void _delay_debounce(void)
{
    for (volatile uint32_t i = 0u; i < 8000u; i++);
}

/* ─── Délai propagation signal (quelques µs) ────────────────────────────── */
static void _delay_propagation(void)
{
    for (volatile uint32_t i = 0u; i < 10u; i++);
}

/* ─── Active l'horloge GPIO via RCC->IOPENR ──────────────────────────────── *
 *   Même logique que button.c : (adresse - base) / 0x400 = numéro de port   */
static void _enable_gpio_clock(GPIO_TypeDef *port)
{
    uint8_t nb_port = (uint8_t)(((uint32_t)port - IOPPERIPH_BASE) / 0x400U);
    RCC->IOPENR |= (1U << nb_port);
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  Keypad_Init
 * ═══════════════════════════════════════════════════════════════════════════ */
void Keypad_Init(KEYPAD_TypeDef *kp,
                 GPIO_TypeDef *row_ports[], uint8_t row_pins[],
                 GPIO_TypeDef *col_ports[], uint8_t col_pins[])
{
    kp->last_key = KEYPAD_NONE;

    /* ── Mémoriser les pins ─────────────────────────────────────────── */
    for (uint8_t i = 0u; i < KEYPAD_ROWS; i++) {
        kp->row_port[i] = row_ports[i];
        kp->row_pin[i]  = row_pins[i];
    }
    for (uint8_t j = 0u; j < KEYPAD_COLS; j++) {
        kp->col_port[j] = col_ports[j];
        kp->col_pin[j]  = col_pins[j];
    }

    /* ── Lignes : sorties push-pull, état initial HAUT ─────────────── */
    for (uint8_t i = 0u; i < KEYPAD_ROWS; i++) {
        GPIO_TypeDef *port = kp->row_port[i];
        uint8_t       pin  = kp->row_pin[i];

        _enable_gpio_clock(port);

        /* MODER = 01 → sortie */
        port->MODER &= ~(3U << (pin * 2u));
        port->MODER |=  (1U << (pin * 2u));

        /* OTYPER = 0 → push-pull (pas open-drain) */
        port->OTYPER &= ~(1U << pin);

        /* OSPEEDR = 00 → basse vitesse (suffisant pour un clavier) */
        port->OSPEEDR &= ~(3U << (pin * 2u));

        /* PUPDR = 00 → pas de pull sur les sorties */
        port->PUPDR &= ~(3U << (pin * 2u));

        /* Initialiser la ligne à HAUT (ligne inactive) */
        port->BSRR = (1U << pin);   /* Set atomique */
    }

    /* ── Colonnes : entrées avec pull-up interne ────────────────────── */
    for (uint8_t j = 0u; j < KEYPAD_COLS; j++) {
        GPIO_TypeDef *port = kp->col_port[j];
        uint8_t       pin  = kp->col_pin[j];

        _enable_gpio_clock(port);

        /* MODER = 00 → entrée */
        port->MODER &= ~(3U << (pin * 2u));

        /* PUPDR = 01 → pull-up : colonne lue à 1 au repos, 0 si touche pressée */
        port->PUPDR &= ~(3U << (pin * 2u));
        port->PUPDR |=  (1U << (pin * 2u));
    }
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  Keypad_Scan  — non bloquant
 * ═══════════════════════════════════════════════════════════════════════════
 *
 *  Algorithme de scan ligne par ligne :
 *
 *    Pour chaque ligne i (R0 → R3) :
 *      1. Mettre ligne i à BAS  (active)
 *      2. Attendre propagation  (~µs)
 *      3. Lire les 4 colonnes
 *         → Si colonne j = 0  →  touche [i][j] pressée
 *            - Anti-rebond : attendre 2 ms, re-lire
 *            - Si toujours 0 → retourner keymap[i][j]
 *      4. Remettre ligne i à HAUT (inactive)
 *
 *  Retourne KEYPAD_NONE si aucune touche pressée.
 * ═══════════════════════════════════════════════════════════════════════════ */
char Keypad_Scan(KEYPAD_TypeDef *kp)
{
    for (uint8_t i = 0u; i < KEYPAD_ROWS; i++) {

        /* 1. Ligne i → BAS (BSRR reset : bit 16+pin) */
        kp->row_port[i]->BSRR = (1U << (kp->row_pin[i] + 16u));

        /* 2. Laisser le signal se propager */
        _delay_propagation();

        /* 3. Lire chaque colonne */
        for (uint8_t j = 0u; j < KEYPAD_COLS; j++) {

            uint32_t col = kp->col_port[j]->IDR & (1U << kp->col_pin[j]);

            if (col == 0u) {

                /* Anti-rebond : confirmer après ~2 ms */
                _delay_debounce();
                col = kp->col_port[j]->IDR & (1U << kp->col_pin[j]);

                if (col == 0u) {
                    /* Touche confirmée → remettre ligne HIGH avant de sortir */
                    kp->row_port[i]->BSRR = (1U << kp->row_pin[i]);
                    kp->last_key = keymap[i][j];
                    return keymap[i][j];
                }
            }
        }

        /* 4. Ligne i → HAUT (BSRR set : bit pin) */
        kp->row_port[i]->BSRR = (1U << kp->row_pin[i]);
    }

    kp->last_key = KEYPAD_NONE;
    return KEYPAD_NONE;
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  Keypad_WaitKey  — bloquant (appui + relâchement)
 * ═══════════════════════════════════════════════════════════════════════════
 *
 *  1. Boucle jusqu'à détecter un appui (Keypad_Scan != NONE)
 *  2. Boucle jusqu'au relâchement    (Keypad_Scan == NONE)
 *     → évite les répétitions si la touche reste enfoncée
 * ═══════════════════════════════════════════════════════════════════════════ */
char Keypad_WaitKey(KEYPAD_TypeDef *kp)
{
    char key;

    /* Attendre l'appui */
    do {
        key = Keypad_Scan(kp);
    } while (key == KEYPAD_NONE);

    /* Attendre le relâchement */
    while (Keypad_Scan(kp) != KEYPAD_NONE);

    return key;
}
