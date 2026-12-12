#ifndef PROMPTWINDOW_H
#define PROMPTWINDOW_H

#include <Window.h>
#include "Lang.h"
#include <TextControl.h>
#include <Button.h>
#include <LayoutBuilder.h>

class PromptWindow : public BWindow {
public:
    PromptWindow(const char* title, const char* initial, BMessenger target, uint32 what)
        : BWindow(BRect(200, 200, 520, 300), title, B_FLOATING_WINDOW,
                  B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
          fTarget(target), fWhat(what)
    {
        fTextControl = new BTextControl("name", TR("Nazwa:"), initial, nullptr);
        BButton* okBtn = new BButton("ok", "OK", new BMessage('ok  '));
        BButton* cancelBtn = new BButton("cancel", TR("Anuluj"), new BMessage(B_QUIT_REQUESTED));
        SetDefaultButton(okBtn);

        BLayoutBuilder::Group<>(this, B_VERTICAL)
            .SetInsets(B_USE_DEFAULT_SPACING)
            .Add(fTextControl)
            .AddGroup(B_HORIZONTAL)
                .AddGlue()
                .Add(cancelBtn)
                .Add(okBtn)
            .End()
        .End();
        fTextControl->MakeFocus(true);
    }

    virtual void MessageReceived(BMessage* msg) {
        if (msg->what == 'ok  ') {
            BMessage reply(fWhat);
            reply.AddString("name", fTextControl->Text());
            fTarget.SendMessage(&reply);
            PostMessage(B_QUIT_REQUESTED);
        } else {
            BWindow::MessageReceived(msg);
        }
    }
private:
    BTextControl* fTextControl;
    BMessenger fTarget;
    uint32 fWhat;
};
#endif
