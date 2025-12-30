
#include <stdint.h>
uint32_t Brightness=0;
/** * @brief 节点类型定义
 */
typedef enum {
    TYPE_FOLDER, // 目录：点击进入子菜单
    TYPE_DATA,   // 数据：点击开始调整数值
    TYPE_ACTION  // 动作：点击执行回调函数
} MenuType_t;

/** * @brief 菜单节点结构体 (可移植核心)
 */
typedef struct MenuNode {
    const char *Name;        // 菜单项名称
    MenuType_t Type;         // 节点类型
    struct MenuNode *Parent; // 父节点
    struct MenuNode *Child;  // 子节点
    struct MenuNode *Next;   // 同级下一个
    struct MenuNode *Prev;   // 同级上一个

    void (*Callback)(void); // 回调函数指针
    float *ValuePtr;        // 绑定的数据指针
    float Step;             // 调整步长
} MenuNode_t;

/* 外部调用接口 */
void Menu_Init(void);              
void Menu_ProcessKey(uint8_t key); 
void Menu_Proc(void); // 渲染进程，放在调度器中
