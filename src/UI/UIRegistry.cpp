#define NOMINMAX
#include <Windows.h>
#include <algorithm>

#include "UI/UIBase.hpp"
#include "UI/UIRegistry.hpp"
#include "Utils.hpp"

using namespace RC::Unreal;

namespace DynPals {

void UIRegistry::RegisterUI(UIBase* UI) {
  RegisteredUIs.push_back(UI);

  UpdateTickState();
}
bool UIRegistry::OnUObjectDeleted(UObject* Obj) {
        bool bFound = false;
        for (UIBase* UI : RegisteredUIs) {
            if (UI && UI->OnUObjectDeleted(Obj)) {
                bFound = true;
            }
        }
        return bFound;
    }

void UIRegistry::UnregisterUI(UIBase* UI) {
  RegisteredUIs.erase(
      std::remove(RegisteredUIs.begin(), RegisteredUIs.end(), UI),
      RegisteredUIs.end());

  UpdateTickState();
}

void UIRegistry::TickAll(UObject* PlayerController) {
  for (UIBase* UI : RegisteredUIs) {
    UI->ProcessTick(PlayerController);
  }

  // A UI can disappear without its close path running (GC, invalidation), so never keep the lock with nothing open
  if (bIsInputLocked) {
    UpdateInputState(PlayerController);
    UpdateTickState();
  }
}

void UIRegistry::ReapplyInputLock(UObject* PlayerController) {
  if (!bIsInputLocked) return;
  bIsInputLocked = false;
  UpdateInputState(PlayerController);
}

void UIRegistry::UpdateTickState() {
  bRequiresTick = bIsInputLocked;

  for (const UIBase* UI : RegisteredUIs) {
    if (UI && (UI->IsOpen() || UI->IsToggleRequested())) {
      bRequiresTick = true;

      break;
    }
  }
}

void UIRegistry::UpdateInputState(UObject* PlayerController) {
  if (!PlayerController) return;

  bool bNeedsLock = false;

  UIBase* OpenUI = nullptr;

  for (UIBase* UI : RegisteredUIs) {
    if (UI && UI->IsOpen() && UI->RequiresInputLock()) {
      bNeedsLock = true;

      OpenUI = UI;

      break;
    }
  }

  if (bNeedsLock && !bIsInputLocked) {
    Utils::SetPropertyValue<bool>(PlayerController, STR("bShowMouseCursor"),
                                  true);

    Utils::SetPropertyValue<bool>(PlayerController, STR("bEnableClickEvents"),
                                  true);

    Utils::SetPropertyValue<bool>(PlayerController,
                                  STR("bEnableMouseOverEvents"), true);

    if (OpenUI && OpenUI->GetWidget()) {
      UObject* TargetFocusWidget = OpenUI->GetDesiredFocusTarget();
      if (!TargetFocusWidget) TargetFocusWidget = OpenUI->GetWidget();

      UObject* WBL = UObjectGlobals::StaticFindObject<UObject*>(
          nullptr, nullptr, STR("/Script/UMG.Default__WidgetBlueprintLibrary"));

      if (WBL) {
        UFunction* InputModeFunc =
            WBL->GetFunctionByNameInChain(STR("SetInputMode_UIOnlyEx"));

        if (!InputModeFunc) {
          InputModeFunc =
              WBL->GetFunctionByNameInChain(STR("SetInputMode_UIOnly"));
        }

        if (InputModeFunc) {
          struct {
            UObject* TargetPlayerController;
            UObject* InWidgetToFocus;
            uint8_t InMouseLockMode;
            bool bFlushInput;
          } Params{PlayerController, TargetFocusWidget, 0, false};

          WBL->ProcessEvent(InputModeFunc, &Params);
        }
      }

      // Set keyboard/gamepad focus to the specific button!
      Utils::CallFunction(TargetFocusWidget, STR("SetKeyboardFocus"));
    }

    bIsInputLocked = true;

  }

  else if (!bNeedsLock && bIsInputLocked) {
    Utils::SetPropertyValue<bool>(PlayerController, STR("bShowMouseCursor"), false);
    Utils::SetPropertyValue<bool>(PlayerController, STR("bEnableClickEvents"), false);
    Utils::SetPropertyValue<bool>(PlayerController, STR("bEnableMouseOverEvents"), false);

    UObject* WBL = UObjectGlobals::StaticFindObject<UObject*>(
        nullptr, nullptr, STR("/Script/UMG.Default__WidgetBlueprintLibrary"));

    if (WBL) {
      Utils::CallFunction(WBL, STR("SetFocusToGameViewport"));

      UFunction* InputModeFunc =
          WBL->GetFunctionByNameInChain(STR("SetInputMode_GameOnly"));

      if (InputModeFunc) {
        struct {
          UObject* PC;
          bool bConsume;
        } InputModeParams{PlayerController, false};

        WBL->ProcessEvent(InputModeFunc, &InputModeParams);
      }
    }

    bIsInputLocked = false;
  }
}

void UIRegistry::InvalidateAllUIs() {
  for (UIBase* UI : RegisteredUIs) {
    if (UI) {
      UI->InvalidateWidget();
    }
  }
  bIsInputLocked = false;
  UpdateTickState();
}

}  // namespace DynPals