#pragma once
#include <vector>
#include <Unreal/UObjectGlobals.hpp>

namespace DynPals {

    class UIBase {
    public:
        UIBase();
        virtual ~UIBase();
        

        // Toggles open/close state
        void RequestToggle();
        
        // Silently refreshes the UI without closing it
        void RequestRebuild();

        void InvalidateWidget();

        
        bool IsOpen() const { return bIsOpen; }
        bool IsToggleRequested() const { return bToggleRequested; }
        bool RequiresInputLock() const { return bRequiresInputLock; }
        RC::Unreal::UObject* GetWidget() const { return MyWidget; }
        virtual RC::Unreal::UObject* GetDesiredFocusTarget() const { return MyWidget; }
        virtual bool OnUObjectDeleted(RC::Unreal::UObject* Obj);

        void ProcessTick(RC::Unreal::UObject* PlayerController);

    protected:
        // Lifecycle Hooks
        virtual bool OnSetup() { return true; } // Return false to abort opening
        virtual void OnOpen() {}                // Called when widget is un-collapsed or built
        virtual void OnClose() {}
        virtual void OnInvalidate() {} 
        
        virtual void BuildWidget() = 0;
        virtual void OnTickUI() {}

        void DestroyWidget();

        // Removes every widget this UI created that is no longer MyWidget from the viewport.
        // Guarantees nothing we built can stay on screen once we stop tracking it.
        void PurgeStaleWidgets();

        RC::Unreal::UObject* MyWidget = nullptr;
        RC::Unreal::UObject* CurrentPlayerController = nullptr;
        
        bool bIsOpen = false;
        bool bRequiresInputLock = true;
        bool bCloseOnEscape = true;
        bool bCloseOnFocusLost = true; // Alt+Tab closes the UI cleanly instead of leaving it half-alive

    private:
        bool bToggleRequested = false;
        bool bRebuildRequested = false;
        bool bWasEscapeDown = false;
        std::vector<RC::Unreal::UObject*> OwnedWidgets; // Every root widget BuildWidget() produced
    };
}