#include "CoreClient.hpp"
#include "InputConfig.hpp"
#include <gtk/gtk.h>
#include <SDL.h>
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

using namespace cipherlynx;

class Frontend {
public:
    int run(int argc,char** argv);
private:
    Machine machine_;
    InputConfig applied_, editing_;
    GtkWidget *main_=nullptr,*canvas_=nullptr,*status_=nullptr,*inputWindow_=nullptr,*deviceLabel_=nullptr,*captureLabel_=nullptr;
    std::array<GtkWidget*,kButtonCount> keyLabels_{},padLabels_{};
    SDL_GameController* controller_=nullptr;
    SDL_JoystickID controllerId_=-1;
    SDL_AudioDeviceID audioDevice_=0;
    bool sdlReady_=false, wasPaused_=false;
    int captureIndex_=-1;
    bool capturePad_=false;
    std::array<bool,kButtonCount> pressedKeys_{};
    std::array<uint32_t,CL_SCREEN_WIDTH*CL_SCREEN_HEIGHT> displayPixels_{};
    static gboolean onTick(gpointer data);
    void tick();
    void scanControllers();
    void openController(int joystickIndex);
    void refreshStatus();
    void refreshInputWindow();
    void chooseBios();
    void chooseRom();
    std::string fileDialog(const char* title,const char* filterName,const char* pattern);
    void reset();
    void showError(const std::string& title, const std::string& details);
    void showInputWindow();
    void closeInputWindow();
    void beginCapture(int index,bool pad);
    void setControllerBinding(int code,bool axis,int direction);
    void endCapture();
    void saveInput();
    void resetBindings();
    void keyboardChanged(guint key,bool down);
    static gboolean onKeyPress(GtkWidget*, GdkEventKey* event,gpointer self);
    static gboolean onKeyRelease(GtkWidget*, GdkEventKey* event,gpointer self);
    static gboolean onDialogKeyPress(GtkWidget*, GdkEventKey* event,gpointer self);
    static gboolean onDeleteInput(GtkWidget*,GdkEvent*,gpointer self);
    static void onMenu(GtkWidget*,gpointer data);
    static void onBindingButton(GtkWidget*,gpointer self);
    static gboolean onDraw(GtkWidget*,cairo_t* cr,gpointer data);
};

void Frontend::showError(const std::string& title,const std::string& details) {
    auto* d=gtk_message_dialog_new(GTK_WINDOW(main_),GTK_DIALOG_MODAL,GTK_MESSAGE_ERROR,
                                   GTK_BUTTONS_OK,"%s",title.c_str());
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d),"%s",details.c_str());
    gtk_dialog_run(GTK_DIALOG(d)); gtk_widget_destroy(d);
}
std::string Frontend::fileDialog(const char* title,const char* filterName,const char* pattern) {
    auto* dlg=gtk_file_chooser_native_new(title,GTK_WINDOW(main_),GTK_FILE_CHOOSER_ACTION_OPEN,"Open","Cancel");
    auto* filter=gtk_file_filter_new(); gtk_file_filter_set_name(filter,filterName);
    gtk_file_filter_add_pattern(filter,pattern);
    // Both native dialogs have an "All files" escape hatch, but common extensions
    // should be visible without changing the chooser's active filter.
    if (std::string(pattern)=="*.img") {
        gtk_file_filter_add_pattern(filter,"*.IMG");
        gtk_file_filter_add_pattern(filter,"*.rom");
        gtk_file_filter_add_pattern(filter,"*.ROM");
        gtk_file_filter_add_pattern(filter,"*.bin");
        gtk_file_filter_add_pattern(filter,"*.BIN");
    } else {
        gtk_file_filter_add_pattern(filter,"*.LNX");
        gtk_file_filter_add_pattern(filter,"*.lyx");
        gtk_file_filter_add_pattern(filter,"*.LYX");
        gtk_file_filter_add_pattern(filter,"*.rom");
        gtk_file_filter_add_pattern(filter,"*.ROM");
        gtk_file_filter_add_pattern(filter,"*.bin");
        gtk_file_filter_add_pattern(filter,"*.BIN");
        gtk_file_filter_add_pattern(filter,"*.o");
        gtk_file_filter_add_pattern(filter,"*.O");
        gtk_file_filter_add_pattern(filter,"*.zip");
        gtk_file_filter_add_pattern(filter,"*.ZIP");
    }
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dlg),filter);
    auto* all=gtk_file_filter_new(); gtk_file_filter_set_name(all,"All files");
    gtk_file_filter_add_pattern(all,"*"); gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dlg),all);
    std::string filename;
    if (gtk_native_dialog_run(GTK_NATIVE_DIALOG(dlg))==GTK_RESPONSE_ACCEPT) {
        gchar* value=gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        if (value) {filename=value;g_free(value);}
    }
    g_object_unref(dlg); return filename;
}
void Frontend::chooseBios() {
    const auto file=fileDialog("Load Atari Lynx BIOS","Lynx BIOS images (*.img, *.rom, *.bin)","*.img");
    if (file.empty()) return;
    auto result=persistBootRom(file,persistedBootRomPath());
    if (result.ok) result=machine_.loadBios(persistedBootRomPath());
    if (!result.ok) showError("Unable to load BIOS",result.message);
    refreshStatus();
}
void Frontend::chooseRom() {
    // Deliberately block attempting cartridge startup without BIOS.
    if (!machine_.biosLoaded()) {
        showError("Lynx BIOS required", "Load the 512-byte Atari Lynx boot ROM first using File > Load Lynx BIOS.");
        return;
    }
    const auto file=fileDialog("Load Atari Lynx ROM","Atari Lynx cartridges (*.lnx, *.lyx, *.rom, *.bin, *.o, *.zip)","*.lnx");
    if (file.empty()) return;
    auto result=machine_.loadCartridge(file);
    if (!result.ok) showError("Unable to load cartridge",result.message);
    refreshStatus();
}
void Frontend::reset() {
    if (machine_.cartridgeLoaded() && !machine_.biosLoaded()) {
        showError("Lynx BIOS required","A boot ROM is required before resetting an active cartridge."); return;
    }
    machine_.reset(); pressedKeys_.fill(false); refreshStatus(); gtk_widget_queue_draw(canvas_);
}
void Frontend::refreshStatus() {
    std::string label=machine_.biosLoaded()?"BIOS: installed":"BIOS: missing";
    label += "    |    ";
    label += machine_.cartridgeLoaded() ? "Cartridge: loaded" : "Cartridge: none";
    label += "    |    Input: ";
    label += controller_ ? "Gamepad" : "Keyboard";
    if (machine_.paused()) label += "    |    Paused";
    if (machine_.cartridgeLoaded()) label += "    |    Experimental emulation (CP08)";
    gtk_label_set_text(GTK_LABEL(status_),label.c_str());
}
void Frontend::openController(int index) {
    if (!sdlReady_ || !SDL_IsGameController(index)) return;
    auto* opened=SDL_GameControllerOpen(index);
    if (!opened) return;
    if (controller_) SDL_GameControllerClose(controller_);
    controller_=opened;
    controllerId_=SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller_));
    pressedKeys_.fill(false);
    refreshStatus(); refreshInputWindow();
}
void Frontend::scanControllers() {
    if (!sdlReady_) return;
    if (controller_ && SDL_GameControllerGetAttached(controller_)) return;
    if (controller_) { SDL_GameControllerClose(controller_); controller_=nullptr; controllerId_=-1; }
    for (int i=0;i<SDL_NumJoysticks();++i) {
        if (SDL_IsGameController(i)) { openController(i); break; }
    }
    refreshStatus(); refreshInputWindow();
}
void Frontend::tick() {
    if (sdlReady_) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type==SDL_CONTROLLERDEVICEADDED) scanControllers();
            else if (event.type==SDL_CONTROLLERDEVICEREMOVED) {
                if (controllerId_==event.cdevice.which) {
                    SDL_GameControllerClose(controller_); controller_=nullptr;controllerId_=-1;
                    scanControllers();
                }
            } else if (event.type==SDL_CONTROLLERBUTTONDOWN && captureIndex_>=0 && capturePad_ &&
                       controller_ && event.cbutton.which==controllerId_) {
                setControllerBinding(event.cbutton.button,false,0);
            } else if (event.type==SDL_CONTROLLERAXISMOTION && captureIndex_>=0 && capturePad_ &&
                       controller_ && event.caxis.which==controllerId_ &&
                       (event.caxis.value>24000 || event.caxis.value< -24000)) {
                setControllerBinding(event.caxis.axis,true,event.caxis.value>0?1:-1);
            }
        }
    }
    if (inputWindow_) machine_.input().clear();
    else applied_.updateCoreInput(machine_.input(),pressedKeys_,controller_);
    machine_.syncInput();
    if(machine_.biosLoaded() && machine_.cartridgeLoaded() && !machine_.paused()){
        if(machine_.frame() && machine_.copyFrame(displayPixels_))
            gtk_widget_queue_draw(canvas_);
        // SDL queued mono audio is a provisional path, not analog accuracy.
        // Keep at most ~200ms buffered and discard stale queued audio if late.
        if(audioDevice_){
            std::array<int16_t,2048> pcm{};
            auto count=machine_.readAudio(pcm.data(),pcm.size());
            if(SDL_GetQueuedAudioSize(audioDevice_)>CL_AUDIO_RATE*sizeof(int16_t)/5)
                SDL_ClearQueuedAudio(audioDevice_);
            if(count)SDL_QueueAudio(audioDevice_,pcm.data(),static_cast<Uint32>(count*sizeof(int16_t)));
        }
    } else if(audioDevice_) SDL_ClearQueuedAudio(audioDevice_);
}
gboolean Frontend::onTick(gpointer data) { static_cast<Frontend*>(data)->tick(); return G_SOURCE_CONTINUE; }
void Frontend::keyboardChanged(guint key,bool down) {
    if (controller_ || inputWindow_) return;
    key=gdk_keyval_to_lower(key);
    for (std::size_t i=0;i<kButtonCount;++i)
        if (gdk_keyval_to_lower(applied_.binding(i).key)==key) pressedKeys_[i]=down;
}
gboolean Frontend::onKeyPress(GtkWidget*,GdkEventKey* ev,gpointer ptr) {
    static_cast<Frontend*>(ptr)->keyboardChanged(ev->keyval,true);return FALSE;
}
gboolean Frontend::onKeyRelease(GtkWidget*,GdkEventKey* ev,gpointer ptr) {
    static_cast<Frontend*>(ptr)->keyboardChanged(ev->keyval,false);return FALSE;
}
gboolean Frontend::onDialogKeyPress(GtkWidget*,GdkEventKey* ev,gpointer ptr) {
    auto* self=static_cast<Frontend*>(ptr);
    if (self->captureIndex_<0 || self->capturePad_) return FALSE;
    self->editing_.binding(self->captureIndex_).key=gdk_keyval_to_lower(ev->keyval);
    self->endCapture();return TRUE;
}
void Frontend::refreshInputWindow() {
    if (!inputWindow_) return;
    const char* name=controller_ ? SDL_GameControllerName(controller_) : nullptr;
    std::string device=controller_ ? std::string("Gamepad connected: ")+(name ? name : "Unknown controller") :
                                    "No gamepad detected — keyboard active";
    gtk_label_set_text(GTK_LABEL(deviceLabel_),device.c_str());
    for (std::size_t i=0;i<kButtonCount;++i) {
        gtk_label_set_text(GTK_LABEL(keyLabels_[i]),editing_.keyboardName(i).c_str());
        gtk_label_set_text(GTK_LABEL(padLabels_[i]),editing_.controllerName(i).c_str());
    }
}
void Frontend::endCapture() {
    captureIndex_=-1;
    gtk_label_set_text(GTK_LABEL(captureLabel_),"Click Bind beside any action to change its mapping.");
    refreshInputWindow();
}
void Frontend::beginCapture(int index,bool pad) {
    if (pad && !controller_) {
        gtk_label_set_text(GTK_LABEL(captureLabel_),"Connect a gamepad to bind a gamepad control."); return;
    }
    captureIndex_=index;capturePad_=pad;
    std::string message=std::string("Press a ")+(pad?"gamepad button or move an axis":"keyboard key")+
        " for "+buttonName(static_cast<Button>(index))+"...";
    gtk_label_set_text(GTK_LABEL(captureLabel_),message.c_str());
    gtk_widget_set_can_focus(inputWindow_,TRUE);
    gtk_widget_grab_focus(inputWindow_);
}
void Frontend::setControllerBinding(int code,bool axis,int direction) {
    if (captureIndex_<0 || !capturePad_) return;
    editing_.binding(captureIndex_).controller={axis,code,direction};
    endCapture();
}
void Frontend::onBindingButton(GtkWidget* button,gpointer ptr) {
    auto* self=static_cast<Frontend*>(ptr);
    int i=GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button),"action-index"));
    bool pad=GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button),"controller")) != 0;
    self->beginCapture(i,pad);
}
void Frontend::resetBindings() { editing_.defaults();endCapture(); }
void Frontend::saveInput() {
    // The user may continue with a live modified mapping even if persistence fails.
    applied_=editing_; pressedKeys_.fill(false);
    auto result=applied_.save(inputConfigPath());
    if (!result.ok) showError("Input configuration not saved",result.message);
    else gtk_label_set_text(GTK_LABEL(captureLabel_),"Bindings saved. Return to the emulator when ready.");
    refreshInputWindow();
}
void Frontend::closeInputWindow() {
    if (!inputWindow_) return;
    // Return applies even unsaved changes; Save is explicit persistence.
    applied_=editing_; pressedKeys_.fill(false);
    captureIndex_=-1;
    auto* dialog=inputWindow_;inputWindow_=nullptr;
    gtk_widget_destroy(dialog);
    machine_.setPaused(wasPaused_);
    refreshStatus();
}
gboolean Frontend::onDeleteInput(GtkWidget*,GdkEvent*,gpointer ptr) {
    static_cast<Frontend*>(ptr)->closeInputWindow();return TRUE;
}
void Frontend::showInputWindow() {
    if (inputWindow_) {gtk_window_present(GTK_WINDOW(inputWindow_));return;}
    editing_=applied_; wasPaused_=machine_.paused();machine_.setPaused(true);
    pressedKeys_.fill(false);captureIndex_=-1;
    inputWindow_=gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(inputWindow_),"CipherLynx — Input Configuration");
    gtk_window_set_default_size(GTK_WINDOW(inputWindow_),720,570);
    gtk_window_set_transient_for(GTK_WINDOW(inputWindow_),GTK_WINDOW(main_));
    gtk_window_set_modal(GTK_WINDOW(inputWindow_),TRUE);
    gtk_container_set_border_width(GTK_CONTAINER(inputWindow_),16);
    g_signal_connect(inputWindow_,"delete-event",G_CALLBACK(onDeleteInput),this);
    g_signal_connect(inputWindow_,"key-press-event",G_CALLBACK(onDialogKeyPress),this);
    auto* content=gtk_box_new(GTK_ORIENTATION_VERTICAL,12);
    gtk_container_add(GTK_CONTAINER(inputWindow_),content);
    auto* heading=gtk_label_new("Keyboard and Gamepad Mappings");
    gtk_widget_set_halign(heading,GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(content),heading,FALSE,FALSE,0);
    deviceLabel_=gtk_label_new("");gtk_widget_set_halign(deviceLabel_,GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(content),deviceLabel_,FALSE,FALSE,0);
    captureLabel_=gtk_label_new("Click Bind beside any action to change its mapping.");
    gtk_widget_set_halign(captureLabel_,GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(content),captureLabel_,FALSE,FALSE,0);
    auto* scroller=gtk_scrolled_window_new(nullptr,nullptr);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroller),GTK_POLICY_NEVER,GTK_POLICY_AUTOMATIC);
    gtk_box_pack_start(GTK_BOX(content),scroller,TRUE,TRUE,0);
    auto* grid=gtk_grid_new();gtk_grid_set_row_spacing(GTK_GRID(grid),12);
    gtk_grid_set_column_spacing(GTK_GRID(grid),18);
    gtk_container_set_border_width(GTK_CONTAINER(grid),10);
    gtk_container_add(GTK_CONTAINER(scroller),grid);
    const char* headers[]={"Action","Keyboard","","Gamepad",""};
    for(int col=0;col<5;++col) {
        auto* text=gtk_label_new(headers[col]);gtk_widget_set_halign(text,GTK_ALIGN_START);
        gtk_grid_attach(GTK_GRID(grid),text,col,0,1,1);
    }
    for (std::size_t i=0;i<kButtonCount;++i) {
        auto* label=gtk_label_new(buttonName(static_cast<Button>(i)));
        gtk_widget_set_halign(label,GTK_ALIGN_START);
        gtk_grid_attach(GTK_GRID(grid),label,0,static_cast<int>(i)+1,1,1);
        keyLabels_[i]=gtk_label_new("");gtk_widget_set_halign(keyLabels_[i],GTK_ALIGN_START);
        gtk_grid_attach(GTK_GRID(grid),keyLabels_[i],1,static_cast<int>(i)+1,1,1);
        auto* keyButton=gtk_button_new_with_label("Bind");
        g_object_set_data(G_OBJECT(keyButton),"action-index",GINT_TO_POINTER(static_cast<int>(i)));
        g_object_set_data(G_OBJECT(keyButton),"controller",GINT_TO_POINTER(0));
        g_signal_connect(keyButton,"clicked",G_CALLBACK(onBindingButton),this);
        gtk_grid_attach(GTK_GRID(grid),keyButton,2,static_cast<int>(i)+1,1,1);
        padLabels_[i]=gtk_label_new("");gtk_widget_set_halign(padLabels_[i],GTK_ALIGN_START);
        gtk_grid_attach(GTK_GRID(grid),padLabels_[i],3,static_cast<int>(i)+1,1,1);
        auto* padButton=gtk_button_new_with_label("Bind");
        g_object_set_data(G_OBJECT(padButton),"action-index",GINT_TO_POINTER(static_cast<int>(i)));
        g_object_set_data(G_OBJECT(padButton),"controller",GINT_TO_POINTER(1));
        g_signal_connect(padButton,"clicked",G_CALLBACK(onBindingButton),this);
        gtk_grid_attach(GTK_GRID(grid),padButton,4,static_cast<int>(i)+1,1,1);
    }
    auto* buttons=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,12);
    gtk_box_pack_end(GTK_BOX(content),buttons,FALSE,FALSE,0);
    auto* defaults=gtk_button_new_with_label("Reset");
    auto* save=gtk_button_new_with_label("Save");
    auto* back=gtk_button_new_with_label("Return");
    gtk_box_pack_start(GTK_BOX(buttons),defaults,TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(buttons),save,TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(buttons),back,TRUE,TRUE,0);
    g_signal_connect_swapped(defaults,"clicked",G_CALLBACK(+[](Frontend* self){self->resetBindings();}),this);
    g_signal_connect_swapped(save,"clicked",G_CALLBACK(+[](Frontend* self){self->saveInput();}),this);
    g_signal_connect_swapped(back,"clicked",G_CALLBACK(+[](Frontend* self){self->closeInputWindow();}),this);
    refreshInputWindow();gtk_widget_show_all(inputWindow_);refreshStatus();
}
void Frontend::onMenu(GtkWidget* widget,gpointer ptr) {
    auto* self=static_cast<Frontend*>(ptr);
    const int action=GPOINTER_TO_INT(g_object_get_data(G_OBJECT(widget),"action"));
    switch (action) {
        case 0:self->chooseRom();break;
        case 1:self->chooseBios();break;
        case 2:self->reset();break;
        case 3:gtk_main_quit();break;
        case 4:self->showInputWindow();break;
    }
}
gboolean Frontend::onDraw(GtkWidget* widget,cairo_t* cr,gpointer ptr) {
    auto* self=static_cast<Frontend*>(ptr);
    GtkAllocation size;gtk_widget_get_allocation(widget,&size);
    cairo_set_source_rgb(cr,0,0,0);cairo_paint(cr);
    if(!self->machine_.cartridgeLoaded() || !self->machine_.biosLoaded())return FALSE;
    constexpr double w=CL_SCREEN_WIDTH,h=CL_SCREEN_HEIGHT;
    const double scale=std::min(size.width/w,size.height/h);
    if(scale<=0)return FALSE;
    const double dx=(size.width-w*scale)*0.5,dy=(size.height-h*scale)*0.5;
    auto* surface=cairo_image_surface_create_for_data(
        reinterpret_cast<unsigned char*>(self->displayPixels_.data()),
        CAIRO_FORMAT_ARGB32,CL_SCREEN_WIDTH,CL_SCREEN_HEIGHT,CL_SCREEN_WIDTH*4);
    if(cairo_surface_status(surface)!=CAIRO_STATUS_SUCCESS){cairo_surface_destroy(surface);return FALSE;}
    cairo_save(cr);cairo_translate(cr,dx,dy);cairo_scale(cr,scale,scale);
    cairo_set_source_surface(cr,surface,0,0);
    cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_NEAREST);
    cairo_paint(cr);cairo_restore(cr);cairo_surface_destroy(surface);
    return FALSE;
}
int Frontend::run(int argc,char** argv) {
    if (!gtk_init_check(&argc,&argv)) {std::cerr<<"GTK display unavailable. Set DISPLAY or run from a desktop session.\n";return 1;}
    if (SDL_Init(SDL_INIT_GAMECONTROLLER|SDL_INIT_JOYSTICK)==0) {
        sdlReady_=true; SDL_GameControllerEventState(SDL_ENABLE);
    } else std::cerr<<"SDL gamepad subsystem unavailable: "<<SDL_GetError()<<" (keyboard works).\n";
    if(SDL_InitSubSystem(SDL_INIT_AUDIO)==0){
        SDL_AudioSpec wanted{};wanted.freq=CL_AUDIO_RATE;wanted.format=AUDIO_S16SYS;
        wanted.channels=1;wanted.samples=1024;
        audioDevice_=SDL_OpenAudioDevice(nullptr,0,&wanted,nullptr,0);
        if(audioDevice_)SDL_PauseAudioDevice(audioDevice_,0);
        else std::cerr<<"SDL output audio unavailable: "<<SDL_GetError()<<"\n";
    }
    applied_.load(inputConfigPath());
    const auto boot=persistedBootRomPath();
    if (std::filesystem::exists(boot)) {
        auto result=machine_.loadBios(boot);
        if (!result.ok) std::cerr<<"Saved BIOS invalid: "<<result.message<<'\n';
    }
    main_=gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_icon_name(GTK_WINDOW(main_),"io.hodgkinsstudios.CipherLynx");
    gtk_window_set_title(GTK_WINDOW(main_),"CipherLynx v0.1 — Atari Lynx Emulator");
    gtk_window_set_default_size(GTK_WINDOW(main_),960,680);
    g_signal_connect(main_,"destroy",G_CALLBACK(+[](GtkWidget*,gpointer){gtk_main_quit();}),nullptr);
    g_signal_connect(main_,"key-press-event",G_CALLBACK(onKeyPress),this);
    g_signal_connect(main_,"key-release-event",G_CALLBACK(onKeyRelease),this);
    auto* css=gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,"window, menu, menubar, button, label { font-size: 16px; }",-1,nullptr);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),GTK_STYLE_PROVIDER(css),
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css);
    auto* layout=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);gtk_container_add(GTK_CONTAINER(main_),layout);
    auto* menu=gtk_menu_bar_new();gtk_box_pack_start(GTK_BOX(layout),menu,FALSE,FALSE,0);
    auto* fileRoot=gtk_menu_item_new_with_label("File");
    auto* configRoot=gtk_menu_item_new_with_label("Config");
    gtk_menu_shell_append(GTK_MENU_SHELL(menu),fileRoot);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu),configRoot);
    auto* fileMenu=gtk_menu_new();gtk_menu_item_set_submenu(GTK_MENU_ITEM(fileRoot),fileMenu);
    auto* configMenu=gtk_menu_new();gtk_menu_item_set_submenu(GTK_MENU_ITEM(configRoot),configMenu);
    auto add=[this](GtkWidget* submenu,const char* label,int action) {
        auto* item=gtk_menu_item_new_with_label(label);
        gtk_menu_shell_append(GTK_MENU_SHELL(submenu),item);
        g_object_set_data(G_OBJECT(item),"action",GINT_TO_POINTER(action));
        g_signal_connect(item,"activate",G_CALLBACK(onMenu),this);
    };
    add(fileMenu,"Load Atari Lynx ROM",0);
    add(fileMenu,"Load Lynx BIOS",1);
    add(fileMenu,"Reset",2);
    add(fileMenu,"Exit",3);
    add(configMenu,"Input",4);
    canvas_=gtk_drawing_area_new();gtk_widget_set_hexpand(canvas_,TRUE);
    gtk_widget_set_vexpand(canvas_,TRUE);gtk_box_pack_start(GTK_BOX(layout),canvas_,TRUE,TRUE,0);
    g_signal_connect(canvas_,"draw",G_CALLBACK(onDraw),this);
    status_=gtk_label_new("");gtk_widget_set_margin_top(status_,7);gtk_widget_set_margin_bottom(status_,7);
    gtk_box_pack_start(GTK_BOX(layout),status_,FALSE,FALSE,0);
    gtk_widget_show_all(main_);
    scanControllers();refreshStatus();
    guint pollSource=g_timeout_add(16,onTick,this);
    gtk_main();
    g_source_remove(pollSource);
    if (inputWindow_) {gtk_widget_destroy(inputWindow_);inputWindow_=nullptr;}
    if (controller_) SDL_GameControllerClose(controller_);
    if(audioDevice_){SDL_ClearQueuedAudio(audioDevice_);SDL_CloseAudioDevice(audioDevice_);}
    SDL_Quit();
    return 0;
}
int main(int argc,char** argv) {
    Frontend app;return app.run(argc,argv);
}
