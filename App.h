#ifndef APP_H
#define APP_H

#include <Application.h>
#include "MainWindow.h"

class App : public BApplication {
public:
                    App();
    virtual void    ReadyToRun();
    virtual void    AboutRequested();
    virtual void    MessageReceived(BMessage* message);
    virtual void    RefsReceived(BMessage* message);
    virtual void    ArgvReceived(int32 argc, char** argv);

private:
    MainWindow*     fMainWindow;
    bool            fOpenedExternal;
};
#endif
