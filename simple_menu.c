#include "simple_menu.h"
#include <stdio.h>

/* ===========================================================
 * 步骤 1: 静态节点声明 (定义菜单里所有的“盒子”)
 * =========================================================== */
// TODO: 在这里定义你的台灯菜单节点，例如：根节点、灯光设置节点、亮度调节节点
static MenuNode_t Node_Root;
static MenuNode_t Node_Light_Set,Node_Reset;
static MenuNode_t Node_Brightness,Node_ColorTemp;

/* ===========================================================
 * 步骤 2: 当前状态变量
 * =========================================================== */
//static MenuNode_t *Current_Node; // 记录当前“手电筒”指着哪个盒子
static uint8_t Edit_Mode = 0;    // 0:导航, 1:编辑
static MenuNode_t *Current_Node=&Node_Root;

// 外部定义的变量
extern float Brightness; 
float ColorTemp = 50.0f; // 默认色温 50
/**
 * @brief 计算当前节点处于第几级菜单
 * @return 0 为根节点，1 为第一级子菜单...
 */
static uint8_t Get_Menu_Level(MenuNode_t *node) {
    uint8_t level = 0;
    MenuNode_t *temp = node;
    while (temp->Parent != NULL) {
        level++;
        temp = temp->Parent;
    }
    return level;
}
/**
 * @brief 重置函数：这是点击 Reset 节点时真正执行的动作
 */
void Do_Reset(void) {
    Brightness = 0.0f;
    ColorTemp = 50.0f;
}
/**
 * @brief 菜单节点绑定函数（连线员）
 * @param node   [当前节点]：正在配置的这个盒子地址
 * @param name   [显示名称]：OLED上显示的文字，如 "1.Light Set"
 * @param type   [节点类型]：它是目录(DIR)、参数(PARAM)还是函数(FUNC)
 * @param parent [父亲钩子]：上一级菜单的地址（按返回键去哪）
 * @param prev   [左边钩子]：同级上一个菜单项（按上键去哪）
 * @param next   [右边钩子]：同级下一个菜单项（按下键去哪）
 * @param child  [孩子钩子]：下一级第一个菜单项（按确定键进哪）
 */
static void Menu_Bind(MenuNode_t *node, const char *name, NodeType_t type, 
                      MenuNode_t *parent, MenuNode_t *prev, MenuNode_t *next, MenuNode_t *child) 
{
    node->Name   = name;    // 贴上名字标签
    node->Type   = type;    // 确定盒子身份
    node->Parent = parent;  // 接上往回走的线
    node->Prev   = prev;    // 接上往上翻的线
    node->Next   = next;    // 接上往下翻的线
    node->Child  = child;   // 接上往里钻的线
    
    // 初始化默认值，防止野指针
    node->ValuePtr = NULL;  // 默认不绑定变量
    node->Callback = NULL;  // 默认不执行函数
    node->Step     = 1.0f;  // 默认调参步长为 1
}

/**
 * @brief 初始化菜单树结构 (手动连线)
 */
void Menu_Init(void)
{
    // 1. 连线：根节点、灯光设置、亮度调节
    // 这里需要连续调用三次 Menu_Bind
    Menu_Bind(&Node_Root, "Root", TYPE_FOLDER, NULL, NULL, NULL, &Node_Light_Set);
    //二级目录1
    Menu_Bind(&Node_Light_Set, "1.Light Set", TYPE_FOLDER, &Node_Root, NULL, &Node_Reset, &Node_Brightness);
    //二级目录2
    Menu_Bind(&Node_Reset, "2.Reset", TYPE_ACTION, &Node_Root, &Node_Light_Set, &Node_Light_Set, NULL);
    Node_Reset.Callback = Do_Reset; // 挂载重置函数

    //三级目录
    Menu_Bind(&Node_Brightness, "Brightness", TYPE_DATA, &Node_Light_Set, NULL, &Node_ColorTemp, NULL);
    Node_Brightness.ValuePtr = &Brightness;
    Node_Brightness.Step     = 0.1f;

    Menu_Bind(&Node_ColorTemp, "ColorTemp", TYPE_DATA, &Node_Light_Set, &Node_Brightness, &Node_Brightness, NULL);
    Node_ColorTemp.ValuePtr = &ColorTemp;
    Node_ColorTemp.Step     = 1.0f;

    // 3. 设置初始停留在哪个节点
    Current_Node=&Node_Root;//初始停留在根节点
}

/* ===========================================================
 * 步骤 3: 菜单处理核心逻辑 (大脑)
 * =========================================================== */

/**
 * @brief 按键处理核心逻辑
 * @param key 输入的按键值（如 1:下, 2:确定, 3:返回）
 */
void Menu_ProcessKey(uint8_t key) {
    if (key == 0) return; // 无按键按下直接返回

    if (!Edit_Mode) { 
        switch(key){
            case 1://下
                if(Current_Node->Next){
                    Current_Node=Current_Node->Next;
                }
                break;
            case 2://进入子菜单
                        // 如果是目录，钻进孩子
                if(  Current_Node->Type==TYPE_FOLDER && Current_Node->Child){
                    Current_Node=Current_Node->Child;
                }
                        // 如果是数据，变身编辑模式
                else  if(Current_Node->Type==TYPE_DATA){
                    Edit_Mode=1;
                }
                // 如果是动作，执行回调函数
                else  if(Current_Node->Type==TYPE_ACTION){
                    Current_Node->Callback();
                }
                break;
            case 3://返回上一级
                if(Current_Node->Parent){
                    Current_Node=Current_Node->Parent;
                }
                break;
        }

        /* --- 模式 A：导航模式（在菜单间跳走） --- */
        // 1. 处理“下一步”：检查当前节点是否有 Next 钩子，有则让手电筒指向 Next
        // 2. 处理“返回”：检查当前节点是否有 Parent 钩子，有则让手电筒指向 Parent
        // 3. 处理“确定”：
        //    - 如果是目录(TYPE_DIR)且有孩子，就钻进 Child
        //    - 如果是参数(TYPE_PARAM)，就将 Edit_Mode 设为 1（变身编辑模式）
        //    - 如果是功能(TYPE_FUNC)且有回调函数，就执行该 Callback
    } 
    else { 
        switch (key)
        {
        case 1: // 数值增加
            if (Current_Node->ValuePtr)
                *(Current_Node->ValuePtr) += Current_Node->Step;
            break;
        case 3: // 数值减少
            if (Current_Node->ValuePtr)
                *(Current_Node->ValuePtr) -= Current_Node->Step;
            break;
        case 2: // 退出编辑模式
            Edit_Mode = 0;
            break;
        }
        /* --- 模式 B：编辑模式（修改具体数值） --- */
        // 1. 处理“数值加”：通过 ValuePtr 找到变量地址，加上 Step 步长
        // 2. 处理“数值减”：通过 ValuePtr 找到变量地址，减去 Step 步长
        // 3. 处理“退出”：将 Edit_Mode 设为 0，回到导航模式
    }
}

/**
 * @brief 周期性渲染函数（放在调度器中，如 20ms 一次）
 */
void Menu_Proc(void) {
    char buf[32]; // 用于存放转换后的文字
    OLED_Clear();
     // 1. [顶部栏] 
    // 例如: "L1: [Select]" 或 "L2: [Editing]"
    uint8_t level = Get_Menu_Level(Current_Node);
    sprintf(buf, "L %d: [%s]", level, Edit_Mode ? "Edit" : "View");
    OLED_ShowString(0, 0, buf);
    OLED_ShowString(0, 12, "----------------"); // 分割线

    // 2. [显示名字] 
    sprintf(buf, "> %s", Current_Node->Name);
    OLED_ShowString(0, 28, buf);
    // 3. [显示数值] 判断当前节点是 TYPE_DATA
    //    - 如果在编辑模式，可以额外画个 [ ] 框住数字
    if (Current_Node->Type == TYPE_DATA && Current_Node->ValuePtr ) {
        if(Edit_Mode){
            sprintf(buf,"Value:[%f]",*(float *)Current_Node->ValuePtr);
        }
        else{
            sprintf(buf,"Value:%f",*(float *)Current_Node->ValuePtr);
        }
        OLED_ShowString(0, 48, buf);
    }
    // 5. [刷新] 调用底层的刷新函数（如 OLED_ShowFrame），将显存送往硬件
    OLED_ShowFrame();
}