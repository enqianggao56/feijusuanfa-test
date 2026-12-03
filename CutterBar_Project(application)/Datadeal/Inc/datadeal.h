/* USER CODE BEGIN Header */
/**
******************************************************************************
* @file          :   
* @brief         :   
*                  
******************************************************************************
*/
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __DATADEAL_H
#define __DATADEAL_H

/* Includes ------------------------------------------------------------------*/
#include "app_cfg.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

typedef enum
{
    Tetragonum = 0, // 方形
    Round,          // 圆形
}eTargetShape;

/* Cutter Machine Parameter Struct List */
typedef struct
{
    struct{
        float mix;
        float max;
    }speed;     // 速度
    struct{
        float mix;
        float max;
    }acc;      // 加速度
    struct
    {
        float mix;
        float max;
    }offset;        // 位移
    float route;    // 总行程
}AxisLimitParamsType;

/* work piece parameter list */
typedef struct
{
    eTargetShape shape;     // 形状   
    int length;             // 长度    
    int thickness;          // 厚度    
    int high;               // 高度
    int width;              // 宽度
    int diameter;           // 直径
}WorkpieceOriginParams; // 工件参数

typedef struct
{
    float velocity;     // 速度
    float single_len;   // 长度
    float total_len;    // 总长度
}WorkpieceMotionParams; // 工件运动参数

/* cutter head parameters list */
typedef struct
{
    int holdTime;     // 夹紧时间
    int cutterTime;    // 切割时间
    int looseTime;     // 松夹时间
}CutterLockParams;

typedef struct
{
    AxisLimitParamsType limit;
}CutterHeadOriginParams;

typedef struct
{
    uint8_t status; // 状态
    float velocity; // 速度
    float position; // 位置
}CutterHeadMotionParams;

/* cutter head parameters list */
typedef struct
{
    float speed;
    float length;
    float route;            // 总行程
    float end_remain;       // 锯车到达锯床终点的缓冲时间
    float zero_remain;      // 锯车返回起点的缓冲时间
    float S_off;			// 锯车返回起点与零位的距离  
}CutterBedOriginParams; // 车床原始参数

typedef struct
{
	bool zero_detected;	// 检测锯车零位传感器
	bool end_detected;	// 检测锯车终端传感器
    int state;    
}CutterBedMotionParams; // 车床参数

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */


/* USER CODE END EM */

/* Exported value ------------------------------------------------------------*/
/* USER CODE BEGIN EV */


/* USER CODE END EV */

/* Exported functions prototypes ---------------------------------------------*/
/* USER CODE BEGIN EFP */
extern char DeviceVerison[];
           
extern WorkpieceOriginParams workpiece_init;
extern CutterHeadOriginParams cutterhead_init ;
extern CutterBedOriginParams cutterbed_init;

extern WorkpieceMotionParams workpiece;
extern CutterHeadMotionParams cutterhead;
extern CutterBedMotionParams cutterbed;
extern CutterLockParams cutterlock;

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN Private defines */


/* USER CODE END Private defines */
#endif 

/************************ (C) COPYRIGHT  *****END OF FILE****/

