# Coffre-fort électronique — STM32L053R8 (Nucleo)

## Matériel cible

| Paramètre | Valeur |
|-----------|--------|
| Carte | Nucleo-L053R8 |
| MCU | STM32L053R8T — Cortex-M0+, 64 KB Flash, 8 KB RAM |
| Horloge | HSI 16 MHz (sans PLL) |
| Tension GPIO | 3.3V — **PA0, PA4, PA5, PC15, PH0, PH1 non 5V-tolerants** |

---

## Composants

| Composant | Interface | Pins |
|-----------|-----------|------|
| Clavier matriciel 4x4 | GPIO scan | Lignes : PB0, PB1, PB3, PB4 / Colonnes : PB5, PB10, PB11, PB12 |
| LCD 16x2 (HD44780) | I2C1 via PCF8574 | SDA : PB9 (AF4) / SCL : PB8 (AF4) |
| Servomoteur | PWM 50 Hz — TIM22 CH2 | PA7 (AF5) |
| Capteur photovoltaïque | ADC canal 0 — PA0 | PA0 |
| LED Verte | GPIO output | *(à câbler)* |
| LED Rouge | GPIO output | *(à câbler)* |

---

## Architecture logicielle

### Fichiers existants

```
Core/
├── Inc/
│   ├── main.h          — inclusions LL, defines pins Nucleo
│   ├── gpio.h
│   ├── led.h           — struct LED_TypeDef
│   ├── button.h        — struct BUTTON_TypeDef
│   ├── ADC.h
│   ├── PWM.h
│   └── usart.h
└── Src/
    ├── main.c          — point d'entrée, SystemClock_Config (HSI 16 MHz)
    ├── gpio.c          — MX_GPIO_Init() généré CubeMX (PA5 LED, PC13 bouton)
    ├── led.c           — driver LED bare-metal
    ├── button.c        — driver bouton bare-metal (polling + IRQ)
    ├── ADC.c           — driver ADC bare-metal (mode continu)
    ├── PWM.c           — driver PWM bare-metal (TIM2/21/22, canal 1 ou 2)
    └── usart.c         — init USART2 (généré CubeMX)
```

### Fichiers à créer

```
Core/
├── Inc/
│   ├── keypad.h        — ✅ Créé
│   ├── i2c.h           — ✏️ À faire : driver I2C bare-metal
│   ├── lcd.h           — ✏️ À faire : driver LCD HD44780 via I2C
│   └── state_machine.h — ✏️ À faire : machine à états coffre-fort
└── Src/
    ├── keypad.c        — ✅ Créé
    ├── i2c.c
    ├── lcd.c
    └── state_machine.c
```

---

## Détail des modules existants

### `led.c` / `led.h`
Driver bare-metal accès direct registres.

```c
LED_TypeDef led;
Led_init(&led, GPIOA, 5);   // configure MODER + active RCC->IOPENR
Led_turnOn(&led);
Led_turnOff(&led);
Led_toggle(&led);
uint8_t Led_isOn(&led);
```

> Active l'horloge du port via `RCC->IOPENR` en calculant le numéro de port
> depuis l'adresse base `IOPPERIPH_BASE`.
> Commandes GPIO via `ODR` (pas `BSRR` — à améliorer si besoin atomique).

---

### `button.c` / `button.h`
Driver bare-metal bouton, supporte polling et interruption EXTI.

```c
BUTTON_TypeDef btn;
Button_Init(&btn, GPIOC, 13, LL_GPIO_PULL_NO);   // configure MODER + PUPDR
Button_State(&btn);                               // retourne 0 ou 1 (IDR)
Button_enableIRQ(&btn, LL_EXTI_TRIGGER_RISING);   // configure EXTI + NVIC
```

> Les constantes de trigger (`LL_EXTI_TRIGGER_*`) viennent du header LL mais
> la configuration des registres est bare-metal (EXTI->RTSR, FTSR, IMR).

Handlers IRQ déclarés dans `main.c` :

| Handler | Lignes couvertes |
|---------|-----------------|
| `EXTI0_1_IRQHandler` | EXTI0, EXTI1 |
| `EXTI2_3_IRQHandler` | EXTI2, EXTI3 |
| `EXTI4_15_IRQHandler` | EXTI4 à EXTI15 *(corrigé — était `EXTI4_13`)* |

---

### `ADC.c` / `ADC.h`
Driver bare-metal ADC, mode conversion continue.

```c
ADC_init(ADC1, 12, 0);   // résolution 12 bits, canal 0 (PA0)
// Lecture dans la boucle :
while ((ADC1->ISR & ADC_ISR_EOC) == 0);
uint16_t val = ADC1->DR;  // valeur 0–4095
```

Séquence d'initialisation :
1. Horloge ADC : `RCC->APB2ENR |= RCC_APB2ENR_ADCEN`
2. Horloge asynchrone : `CFGR2 |= (1 << 4)`
3. Mode continu : `CFGR1 |= ADC_CFGR1_CONT`
4. Résolution : `CFGR1` bits RES
5. Canal : `CHSELR = (1 << channel)`
6. **Calibration** *(corrigé)* : `CR |= ADCAL` puis attendre
7. Activation : `CR |= ADEN` puis attendre `ADRDY`
8. Démarrage : `CR |= ADSTART`

> **Seuil d'alarme incendie** : valeur > ~2000 (0–4095, à étalonner avec le capteur PV).

---

### `PWM.c` / `PWM.h`
Driver bare-metal PWM générique.

```c
// Fonction alternative GPIO (ex : PA7 → TIM22_CH2 AF5)
AlternateFunction(GPIOA, 7, 5);

// PWM 50 Hz, duty cycle 50% sur TIM22 canal 2
PWM(TIM22, 2, 16000000, 50, 0.5f);
```

**`AlternateFunction(port, pin, af)`** :
1. Active `RCC->IOPENR` *(corrigé — était `RCC->AHBENR` avec un bit SPI2 incorrect)*
2. Configure `MODER = 10` (mode AF)
3. Configure `AFR[0]` ou `AFR[1]` selon numéro de pin

**`PWM(timer, canal, HCLK, freq, duty)`** :
- Calcule ARR = HCLK / freq − 1
- Si ARR > 65535 → applique PSC = 999 automatiquement
- CCR = duty × ARR

> **Pour le servomoteur 50 Hz à 16 MHz** :
> ARR trop grand (319 999) → PSC=999 appliqué → ARR=319, résolution faible.
> Position fermée ≈ CCR=16 (1 ms), neutre ≈ CCR=24 (1.5 ms), ouverte ≈ CCR=32 (2 ms).

---

## Machine à états — comportement attendu

```
VERROUILLÉ ──► SAISIE ──► VÉRIFICATION ──► OUVERT
                              │
                         code faux
                              │
                           ERREUR
                              │ (3× erreurs)
                           BLOQUÉ (10s, LED rouge clignote)

(en parallèle, toujours) : ADC > seuil ──► DANGER
```

| État | LCD | LED Verte | LED Rouge | Servo |
|------|-----|-----------|-----------|-------|
| VERROUILLÉ | — | OFF | OFF | Fermé |
| SAISIE | `****` (saisie en cours) | OFF | OFF | Fermé |
| OUVERT | `ACCÈS OK` | ON | OFF | Ouvert |
| ERREUR | `CODE FAUX` | OFF | ON | Fermé |
| BLOQUÉ | `Bloqué Xs` (décompte) | OFF | Clignote | Fermé |
| DANGER | `DANGER` | OFF | Clignote | *(à définir)* |

---

## Avancement

| Module | Statut |
|--------|--------|
| LED | ✅ Opérationnel |
| Bouton | ✅ Opérationnel |
| ADC (capteur PV) | ✅ Opérationnel *(calibration corrigée)* |
| PWM (servomoteur) | ✅ Opérationnel *(horloge GPIO corrigée)* |
| Clavier matriciel | ✅ Opérationnel |
| I2C | ⬜ À faire |
| LCD | ⬜ À faire |
| Machine à états | ⬜ À faire |

---

### `keypad.c` / `keypad.h`
Driver bare-metal clavier matriciel 4x4.

```c
KEYPAD_TypeDef kp;

GPIO_TypeDef *rows[4] = {GPIOB, GPIOB, GPIOB, GPIOB};
uint8_t       rpins[4] = {0, 1, 3, 4};                    // PB0, PB1, PB3, PB4

GPIO_TypeDef *cols[4] = {GPIOB, GPIOB, GPIOB, GPIOB};
uint8_t       cpins[4] = {5, 10, 11, 12};                 // PB5, PB10, PB11, PB12

Keypad_Init(&kp, rows, rpins, cols, cpins);

char c = Keypad_Scan(&kp);       // Non bloquant : retourne KEYPAD_NONE si rien
char c = Keypad_WaitKey(&kp);    // Bloquant : attend appui + relâchement
```

> **Lignes (R)** = sorties push-pull, HIGH par défaut.
> **Colonnes (C)** = entrées pull-up, lues à 0 quand touche pressée.
> Anti-rebond logiciel ~2 ms (boucle busy-wait à 16 MHz).
> `Keypad_WaitKey` attend aussi le relâchement pour éviter les répétitions.

Carte des touches :
```
  C0    C1    C2    C3
   1     2     3     A    ← R0 (PB0)
   4     5     6     B    ← R1 (PB1)
   7     8     9     C    ← R2 (PB3)
   *     0     #     D    ← R3 (PB4)
```

> Convention dans la machine à états : `*` = effacer, `#` = valider, `A` = changer le code.

---

## Bugs corrigés

| Date | Fichier | Bug | Correction |
|------|---------|-----|------------|
| 2026-03-11 | `ADC.c` | Calibration manquante avant `ADEN` | Ajout `ADCAL` + attente `ADRDY` |
| 2026-03-11 | `PWM.c` | `AlternateFunction()` activait `RCC->AHBENR\|=RCC_APB1ENR_SPI2EN` | Remplacé par calcul numéro port + `RCC->IOPENR` |
| 2026-03-11 | `main.c` | `EXTI4_13_IRQHandler` n'existe pas dans le vecteur (startup) | Renommé `EXTI4_15_IRQHandler` |
| 2026-03-11 | `main.c` | `AlternateFunction(GPIOA, 7, 0)` — AF0 au lieu de AF5 pour TIM22_CH2 | Corrigé en AF5 |
| 2026-03-11 | `ADC.c` | PA0 jamais mis en mode analogique → bruit sur les mesures | Ajout `GPIOA->MODER \|= (3U << channel*2)` |
| 2026-03-11 | `main.c` | `EXTI2_3_IRQHandler` mort (PB3 = sortie clavier) | Supprimé |
| 2026-03-11 | `main.c` | `Button_Led_Polling()` définie mais jamais appelée | Supprimée |
