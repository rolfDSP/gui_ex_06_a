#include <wx/wx.h>
#include "libs/removeableDev/public/inc/removeableDev.hpp"

class MainFrame : public wxFrame {
public:
    MainFrame();
    ~MainFrame();

    enum {
        ID_OPEN = wxID_HIGHEST + 1,
        ID_ADDMENU,
        ID_MENU1,
        ID_VERSION,
    };

private:
    wxMenu* m_fileMenu = NULL;
    wxMenu* m_testMenu = NULL;
    wxMenuBar* m_menubar = NULL;

    wxToolBar* m_toolbar = NULL;

    RemoveableDev* m_dev;

    void onExit(wxCommandEvent&);
    void onOpen(wxCommandEvent& ev);
    void onAddMenu(wxCommandEvent& ev);
    void onMenu1(wxCommandEvent& ev);
    void onVersion(wxCommandEvent& ev);

};