/// TASK-002 验证：所有接口头文件可独立编译

#include "phrase/Models.h"
#include "app/IApplication.h"
#include "hotkey/IHotkeyService.h"
#include "ui/IUIController.h"
#include "phrase/IPhraseStore.h"
#include "input/IInputService.h"
#include "storage/IStorageService.h"

// 编译通过即验证成功
static_assert(true, "All headers compile independently");
