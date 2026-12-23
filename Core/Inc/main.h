/* USER CODE BEGIN Header */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32h7xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */
/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */
/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define LCD_RST_Pin GPIO_PIN_3
#define LCD_RST_GPIO_Port GPIOF
#define ENC3_A_Pin GPIO_PIN_0
#define ENC3_A_GPIO_Port GPIOA
#define FTSW2_Pin GPIO_PIN_7
#define FTSW2_GPIO_Port GPIOE
#define FTSW3_Pin GPIO_PIN_8
#define FTSW3_GPIO_Port GPIOE
#define FTSW1_Pin GPIO_PIN_10
#define FTSW1_GPIO_Port GPIOE
#define ENC2_SW_Pin GPIO_PIN_13
#define ENC2_SW_GPIO_Port GPIOE
#define ENC1_SW_Pin GPIO_PIN_14
#define ENC1_SW_GPIO_Port GPIOE
#define ENC3_SW_Pin GPIO_PIN_15
#define ENC3_SW_GPIO_Port GPIOE
#define ENC3_B_Pin GPIO_PIN_10
#define ENC3_B_GPIO_Port GPIOB
#define ENC2_A_Pin GPIO_PIN_12
#define ENC2_A_GPIO_Port GPIOD
#define ENC2_B_Pin GPIO_PIN_13
#define ENC2_B_GPIO_Port GPIOD
#define LCD_CS_Pin GPIO_PIN_14
#define LCD_CS_GPIO_Port GPIOD
#define LCD_DC_Pin GPIO_PIN_15
#define LCD_DC_GPIO_Port GPIOD
#define TOUCH_IRQ_Pin GPIO_PIN_7
#define TOUCH_IRQ_GPIO_Port GPIOC
#define FTSW4_Pin GPIO_PIN_14
#define FTSW4_GPIO_Port GPIOG
#define ENC1_A_Pin GPIO_PIN_6
#define ENC1_A_GPIO_Port GPIOB
#define ENC1_B_Pin GPIO_PIN_7
#define ENC1_B_GPIO_Port GPIOB
#define TOUCH_CS_Pin GPIO_PIN_9
#define TOUCH_CS_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
