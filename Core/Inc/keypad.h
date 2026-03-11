/*
 * keypad.h
 *
 *  Created on: Mar 2026
 *      Author: pyrog
 */

#ifndef INC_KEYPAD_H_
#define INC_KEYPAD_H_

#include <stdint.h>
#include "stm32l0xx.h"

/* ─── Carte des touches ────────────────────────────────────────────────────
 *
 *   Colonnes →   C0    C1    C2    C3
 *   Lignes  ↓
 *   R0            1     2     3     A
 *   R1            4     5     6     B
 *   R2            7     8     9     C
 *   R3            *     0     #     D
 *
 *   Principe du scan :
 *   - Lignes = SORTIES (push-pull, HIGH par défaut)
 *   - Colonnes = ENTRÉES avec pull-up interne (HIGH au repos)
 *   - On met une ligne à LOW, on lit les colonnes
 *   - Si une colonne lit 0 → touche à l'intersection est pressée
 * ─────────────────────────────────────────────────────────────────────── */

#define KEYPAD_ROWS  4u
#define KEYPAD_COLS  4u
#define KEYPAD_NONE  '\0'   /* Aucune touche pressée */

struct Keypad {
    /* Lignes R0..R3 : configurées en sorties push-pull */
    GPIO_TypeDef *row_port[KEYPAD_ROWS];
    uint8_t       row_pin [KEYPAD_ROWS];

    /* Colonnes C0..C3 : configurées en entrées pull-up */
    GPIO_TypeDef *col_port[KEYPAD_COLS];
    uint8_t       col_pin [KEYPAD_COLS];

    char last_key;   /* Dernière touche retournée */
} typedef KEYPAD_TypeDef;


/**
 * @brief  Initialise le clavier matriciel 4x4.
 *
 * @param  kp        Pointeur vers la structure KEYPAD_TypeDef
 * @param  row_ports Tableau [4] des ports GPIO pour les lignes  (sorties)
 * @param  row_pins  Tableau [4] des numéros de pins pour les lignes
 * @param  col_ports Tableau [4] des ports GPIO pour les colonnes (entrées)
 * @param  col_pins  Tableau [4] des numéros de pins pour les colonnes
 *
 * @note   Active automatiquement les horloges RCC de chaque port utilisé.
 */
void Keypad_Init(KEYPAD_TypeDef *kp,
                 GPIO_TypeDef *row_ports[], uint8_t row_pins[],
                 GPIO_TypeDef *col_ports[], uint8_t col_pins[]);

/**
 * @brief  Scanne le clavier et retourne la touche pressée.
 *
 * @return Caractère ('0'..'9', 'A'..'D', '*', '#') ou KEYPAD_NONE si rien.
 * @note   NON bloquant. Inclut un anti-rebond logiciel (~2 ms par ligne).
 *         Si plusieurs touches sont pressées simultanément, retourne la
 *         première détectée (R0C0 en priorité).
 */
char Keypad_Scan(KEYPAD_TypeDef *kp);

/**
 * @brief  Bloquant : attend qu'une touche soit pressée PUIS relâchée.
 *
 * @return Caractère de la touche.
 * @note   Boucle sur Keypad_Scan(). Utiliser dans la machine à états
 *         uniquement quand l'état courant peut attendre indéfiniment.
 */
char Keypad_WaitKey(KEYPAD_TypeDef *kp);

#endif /* INC_KEYPAD_H_ */
