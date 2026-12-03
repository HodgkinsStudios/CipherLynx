#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace cipherlynx {
class StateCodec;
constexpr int kScreenWidth = 160;
constexpr int kScreenHeight = 102;
constexpr std::size_t kRamSize = 65536;
constexpr std::size_t kBootRomSize = 512;
constexpr std::size_t kLnxHeaderSize = 64;
constexpr std::size_t kMaxCartridgeSize = 16 * 1024 * 1024;
struct Result {
    bool ok=false; std::string message;
    static Result success(std::string msg={}) {return {true,std::move(msg)};}
    static Result failure(std::string msg) {return {false,std::move(msg)};}
};
enum class Button : unsigned {Up,Down,Left,Right,A,B,Option1,Option2,Pause,Count};
constexpr std::size_t kButtonCount=static_cast<std::size_t>(Button::Count);
const char* buttonName(Button);
struct InputState {
    std::array<bool,kButtonCount> held{};
    void set(Button b,bool v){held[static_cast<std::size_t>(b)]=v;}
    bool get(Button b)const{return held[static_cast<std::size_t>(b)];}
    void clear(){held.fill(false);}
};
class BootRom {
public:
    Result load(const std::filesystem::path& path);
    bool present()const{return valid_;}
    const std::array<uint8_t,kBootRomSize>& bytes()const{return bytes_;}
private:
    std::array<uint8_t,kBootRomSize> bytes_{}; bool valid_=false;
};
struct CartridgeHeader {
    bool hasLnxHeader=false;
    bool homebrew=false;
    uint16_t loadAddress=0;
    uint16_t pageSize0=0,pageSize1=0,version=0;
    uint8_t rotation=0,audioIn=0,eepromFlags=0;
    std::string name,manufacturer;
};
class Cartridge {
public:
    Result load(const std::filesystem::path& path);
    bool present()const{return !bytes_.empty();}
    const CartridgeHeader& header()const{return header_;}
    const std::vector<uint8_t>& bytes()const{return bytes_;}
    const std::filesystem::path& source()const{return path_;}
    void clear();
private:
    std::vector<uint8_t> bytes_;
    CartridgeHeader header_{};
    std::filesystem::path path_;
};
// Mikey timer and IRQ subset. The internal event scheduler now uses the
// hardware 16 MHz master tick; the CPU advances individual access edges.
// Variable DTACK and full physical bus arbitration remain future work.
struct Mikey {
    friend class Machine;
    std::array<uint8_t,256> registers{};
    std::array<uint8_t,4> audioLevels{};
    uint16_t prescalerPhase=0; // shared free-running divider (up to 128us on Timer 6), in master ticks
    std::array<uint64_t,8> timerPhase{}; // diagnostic phase mirrors
    std::array<uint64_t,8> timerUnderflows{}; // diagnostic, not exposed through C ABI
    uint8_t pending=0;
    bool cpuBusRequested=false; // true means CPU yielded the bus
    bool suzyDonePending=true; // reset requires SDONEACK
    uint64_t horizontalBlankCount=0;
    uint64_t verticalBlankCount=0; // Timer 2 expiry: VBLANK request source
    static constexpr unsigned kAudioRate=48000;
    static constexpr std::size_t kMaxAudioSamples=48000;
    std::array<uint64_t,4> audioPhase{};
    std::array<uint64_t,4> audioShiftClocks{}; // per-channel oscillator expirations
    uint64_t pcmPhase=0;
    int64_t analogFilterQ16=0; // fixed point approximate 4 kHz Lynx mono RC output
    std::deque<int16_t> pcm;
    std::array<int64_t,2> stereoFilterQ16{};
    std::deque<std::array<int16_t,2>> stereoPcm;
    uint8_t outputMask=15; // host-only DAC mix mask, never changes hardware registers
    bool stereoHardware=true; // Lynx II; Lynx I routes all channels to both ears
    std::size_t readStereo(int16_t* output,std::size_t frameCapacity);
    uint64_t generatedAudioSamples=0;
    // ComLynx UART TX/RX on the local shared wire. External transport not yet connected.
    uint8_t uartControl=0,uartHolding=0,uartShift=0,uartBitsRemaining=0;
    bool uartHoldingFull=false,uartTransmitActive=false;
    bool uartLineHigh=true; // diagnostic TX line: true is idle/mark, false is space
    bool uartParityBit=false;
    uint8_t uartDivider=0,uartRxShift=0,uartRxData=0xff,uartRxPosition=0,uartErrors=0,uartLowBits=0;
    bool uartRxReady=false,uartRxParity=false,uartRxParityLatch=false,uartRxBreak=false;
    bool uartExternalLineHigh=true; // internal test hook for another open-collector transmitter
    bool uartSoftwareIrq=false;
    uint64_t uartTransmittedBytes=0,uartBitClocks=0;
    std::size_t pendingAudio()const {return pcm.size();}
    std::size_t readAudio(int16_t* output,std::size_t capacity);
    void pushAudioSample(); // sample current DAC state at the 48 kHz sample boundary
    void clockAudio(unsigned index,bool software=false);
    void reset();
    uint8_t read(uint8_t reg) const;
    uint8_t read(uint8_t reg);
    void write(uint8_t reg,uint8_t value);
    void advanceCpuCycles(uint64_t cycles);
    void advanceMasterTicks(uint64_t masterTicks); // CP13 precise sub-CPU cycle events
    bool irqPending() const { return pending!=0; }
private:
    void tickTimer(unsigned index,bool software=false);
    void clockSerialBit();
    void updateSerialIrq();
    void receiveSerialBit(bool high);
    unsigned linkedDepth=0; // constrain cyclic programmable timer->audio->timer links
};
// Suzy math unit is clocked independently from the CPU. Sprite scanout is
// initially a bounded diagnostic operation, not a DMA-accurate hardware task.
struct Suzy {
    std::array<uint8_t,256> registers{};
    std::array<uint8_t,16> penMap{};
    uint64_t spriteTicksRemaining=0;
    bool spriteStarted=false;
    uint64_t mathTicksRemaining=0;
    uint64_t mathMasterPhase=0;
    uint32_t mathResult=0,mathAuxiliary=0;
    enum class MathOperation:uint8_t {None,Multiply,Divide};
    MathOperation mathOperation=MathOperation::None;
    bool mathWarning=false,mathCarry=false,unsafeAccess=false;
    void noteCpuAccess(uint8_t reg);
    bool mathNegativeA=false,mathNegativeC=false,mathAccumulate=false;
    void reset();
    uint8_t read(uint8_t reg)const;
    void write(uint8_t reg,uint8_t value);
    void advanceCpuCycles(uint64_t cycles);
    void advanceMasterTicks(uint64_t ticks);
private:
    void scheduleMultiply();
    void scheduleDivide();
    void finishMath();
};
struct Screen {std::array<uint32_t,kScreenWidth*kScreenHeight> pixels{};void reset();};
struct ComLynx {void reset(){}};
struct Timers {std::array<uint64_t,8> counters{};void reset(){counters.fill(0);}};

// 8-bit shift register + 12-bit counter cartridge port. All cartridge
// accesses happen through Suzy $FCB2/$FCB3, NOT a flat CPU ROM mapping.
class CartridgePort {
    friend class Machine;
public:
    void connect(const Cartridge* cartridge){cartridge_=cartridge;}
    void reset();
    void configureCartridge(); // new media, not a console reset
    void advanceMasterTicks(uint64_t ticks);
    uint8_t readIoData(uint8_t data,uint8_t direction) const;
    bool audioInHigh() const;
    const std::filesystem::path& eepromSavePath() const {return eeprom_.savePath;}
    bool eepromSaveError() const {return eeprom_.saveError;}
    void writeData(uint8_t data,uint8_t direction);
    void writeControl(uint8_t value);
    uint8_t readBank(unsigned bank);
    void writeBank(unsigned bank,uint8_t value);
    uint8_t block() const {return shift_;}
    uint16_t offset() const {return offset_;}
    uint64_t strobes() const {return strobes_;}
private:
    const Cartridge* cartridge_=nullptr;
    uint8_t shift_=0, serial_=0, direction_=0, control_=0;
    uint16_t offset_=0;
    uint64_t strobes_=0;
    uint8_t ioData_=0;
    struct Eeprom {
        enum class State {Start,Command,Read,Write,WriteAll,Done};
        enum class Operation {None,Write,Erase,WriteAll,EraseAll};
        State state=State::Start;
        Operation operation=Operation::None;
        std::vector<uint16_t> cells;
        unsigned addressBits=0,wordBits=16,bits=0,address=0;
        uint32_t shift=0;
        uint64_t busy=0;
        bool enabled=false,cs=false,clock=false,output=true;
        std::filesystem::path savePath;
        bool saveError=false,saveBlocked=false;
    } eeprom_;
    void incrementCounter();
    void eepromPins();
    void eepromClock();
    void eepromCommit();
    void loadEeprom();
    void persistEeprom() noexcept;
};
// MAPCTL shadow RAM layout, with explicit Mikey/Suzy/cartridge side effects.
class MemoryBus {
    friend class Machine;
public:
    void connect(const BootRom* boot,Mikey* mikey,Suzy* suzy,const InputState* input,CartridgePort* port);
    void reset();
    uint8_t read(uint16_t address)const;
    void write(uint16_t address,uint8_t value);
    // RAM transactions preserve the half-byte that the Suzy pixel merger did
    // not touch. XOR sprites combine at the actual scheduled write edge.
    // Whole-byte operations retain the original behavior (mask 0xFF).
    struct RamWrite {
        uint16_t address;
        uint8_t value;
        uint8_t mask=0xFF;
        bool xorBits=false;
        bool collisionProbe=false;
    };
    uint8_t peekRam(uint16_t address)const{return staging_?stagedRam_[address]:ram_[address];}
    void pokeRam(uint16_t address,uint8_t value){
        if(!staging_){ram_[address]=value;return;}
        stagedRam_[address]=value;
        if(stagedWrites_.size()<kMaxStagedWrites)stagedWrites_.push_back({address,value});
        else stagingOverflow_=true;
    }
    void pokeRamMasked(uint16_t address,uint8_t mask,uint8_t bits,
                       bool xorBits=false,bool collisionProbe=false){
        const uint8_t current=peekRam(address);
        const uint8_t selected=static_cast<uint8_t>(bits&mask);
        const uint8_t updated=static_cast<uint8_t>(
            (current&~mask) | ((xorBits?(current^selected):selected)&mask));
        if(!staging_){ram_[address]=updated;return;}
        stagedRam_[address]=updated;
        if(stagedWrites_.size()<kMaxStagedWrites)
            stagedWrites_.push_back({address,selected,mask,xorBits,collisionProbe});
        else stagingOverflow_=true;
    }
    // Suzy's diagnostic painter may plan operations against a RAM shadow.
    // The real RAM is modified only when scheduled DMA writes are committed.
    void beginStagedWrites();
    std::vector<RamWrite> endStagedWrites(bool& overflow);
    void commitRamWrite(const RamWrite& write){
        const uint8_t old=ram_[write.address];
        const uint8_t bits=static_cast<uint8_t>(write.value&write.mask);
        ram_[write.address]=static_cast<uint8_t>((old&~write.mask) |
            ((write.xorBits?(old^bits):bits)&write.mask));
    }
    static constexpr std::size_t kMaxStagedWrites=262144;
    uint8_t mapctl()const{return mapctl_;}
    bool instructionMemory(uint16_t a)const {return a<0xFC00 || (a<0xFD00 && (mapctl_&1)) ||
        (a>=0xFD00 && a<0xFE00 && (mapctl_&2)) || (a>=0xFE00 && a!=0xFFF9);}
    // Suzy read DTACK has a documented minimum of nine master ticks.
    unsigned minimumReadTicks(uint16_t a)const {return a>=0xFC00 && a<0xFD00 && !(mapctl_&1) && suzy_?9:5;}
    void setLynxII(bool enabled){lynxII_=enabled;}
    bool lynxII()const{return lynxII_;}
private:
    std::array<uint8_t,kRamSize> ram_{};
    const BootRom* boot_=nullptr;
    Mikey* mikey_=nullptr;
    Suzy* suzy_=nullptr;
    const InputState* input_=nullptr;
    CartridgePort* port_=nullptr;
    uint8_t mapctl_=0;
    bool lynxII_=true; // default keeps Rockwell bit extensions (Lynx II)
    bool staging_=false,stagingOverflow_=false;
    std::array<uint8_t,kRamSize> stagedRam_{};
    std::vector<RamWrite> stagedWrites_;
};

// Functional interpreter for the standard 6502 and CMOS 65C02 instruction set.
// Access-edge timing and interrupt entry are modeled; full physical
// bus timing remains approximate. step() also supports isolated CPU tests.
struct Cpu65SC02 {
    uint8_t a=0,x=0,y=0,p=0x24,sp=0xFD;
    uint16_t pc=0;
    uint64_t ticks=0;
    uint64_t fallbackOpcodes=0; // diagnostic: unknown 65SC02 opcode fallback executions
    bool waiting=false,stopped=false;
    bool fetchStreamOpen=false;
    bool irqPollBlocked=false;
    bool diagnosticWaitStop=false; // isolated synthetic tests only, never normal Lynx execution
    unsigned lastMasterTicks=0;
    uint64_t masterTicks=0;
    void reset(MemoryBus& bus);
    // Optional hardware clock sink: each real or internal CPU cycle is
    // advanced before the corresponding bus transaction. Isolated CPU tests
    // may leave the sink null while retaining cycle accounting.
    using CycleSink=void(*)(void*,unsigned);
    unsigned step(MemoryBus& bus,CycleSink sink=nullptr,void* context=nullptr);
    void interrupt(MemoryBus& bus, bool nmi,CycleSink sink=nullptr,void* context=nullptr);
};

enum class ExecutionStatus {NoBios,NoCartridge,NotImplemented,Rendered};
class Machine {
public:
    Machine();
    std::vector<uint8_t> saveState();
    bool loadState(const uint8_t* data,size_t size);
    void setOutputMask(uint8_t mask){mikey_.outputMask=mask&15;}
    uint8_t outputMask()const{return mikey_.outputMask;}
    void pokeRam(uint16_t a,uint8_t v){bus_.pokeRam(a,v);}
    bool hasEeprom()const{return !port_.eeprom_.cells.empty();}
    uint8_t rotation()const{return cartridge_.header().rotation;}
    Result loadBios(const std::filesystem::path& file);
    Result loadCartridge(const std::filesystem::path& file);
    void reset();
    bool biosLoaded()const{return bios_.present();}
    bool canExecute()const{return bios_.present() || (cartridge_.present() && cartridge_.header().homebrew); }
    bool cartridgeLoaded()const{return cartridge_.present();}
    ExecutionStatus frame();
    void setPaused(bool value){paused_=value;}
    bool paused()const{return paused_;}
    const Cartridge& cartridge()const{return cartridge_;}
    const BootRom& bios()const{return bios_;}
    InputState& input(){return input_;}
    const InputState& input()const{return input_;}
    const Screen& screen()const{return screen_;}
    const Cpu65SC02& cpu()const{return cpu_;}
    MemoryBus& debugBus(){return bus_;} // debugging and tests only
    const MemoryBus& debugBus()const{return bus_;}
    unsigned debugStep(); // nominal timers advanced, not a full game scheduler
    struct TraceReport {uint64_t executed=0,cycles=0;uint16_t pc=0;bool halted=false;};
    TraceReport debugRunInstructions(uint64_t limit);
    struct BudgetReport {uint64_t steps=0,cycles=0,newFrames=0;uint16_t pc=0;bool cpuStopped=false;};
    BudgetReport debugRunBudget(uint32_t nominalCycles); // bounded diagnostic, not realtime
    bool debugCapture4bpp(); // passive LCD scanout for hardware testing only
    struct SpriteReport {uint32_t sprites=0,lines=0,pixels=0;bool supported=true;};
    SpriteReport debugRenderSprites(); // bounded partial renderer, not Suzy DMA
    void debugAdvanceCycles(uint64_t cycles);
    uint64_t debugMasterTicks()const{return masterTicksElapsed_;}
    uint64_t debugLcdCpuWaitTicks()const{return lcdCpuWaitTicks_;}
    uint64_t debugLcdSpriteWaitTicks()const{return lcdSpriteWaitTicks_;}
    // Experimental LCD contention is retained for hardware diagnostics,
    // disabled by default until the real request/grant timing is resolved.
    void debugEnableLcdBusContention(bool enabled){lcdBusContention_=enabled;if(!enabled)lcdBusHoldUntil_=0;}
    void setLynxII(bool enabled){bus_.setLynxII(enabled);mikey_.stereoHardware=enabled;}
    bool lynxII()const{return bus_.lynxII();}
    void debugEnableWaitStop(bool enabled){cpu_.diagnosticWaitStop=enabled;}
    void debugAdvanceMasterTicks(uint64_t ticks); // advance hardware while CPU halted
    struct VideoStatus {uint64_t capturedLines=0,completedFrames=0;uint32_t currentLine=0;};
    VideoStatus debugVideoStatus() const {return {capturedLines_,completedFrames_,lineCursor_};}
    struct DmaStatus {bool armed=false,active=false,cpuSleeping=false;uint64_t remaining=0,completed=0;};
    DmaStatus debugDmaStatus() const {return {(suzy_.registers[0x91]&1)!=0,suzy_.spriteStarted,mikey_.cpuBusRequested,suzy_.spriteTicksRemaining,completedSpriteJobs_};}
    const CartridgePort& debugPort() const {return port_;}
    const Mikey& debugMikey() const {return mikey_;}
    Mikey& debugMikeyMutable() {return mikey_;} // tests only
    uint64_t debugVblankCount() const {return mikey_.verticalBlankCount;}
    uint64_t debugFrameSyncFallbacks() const {return frameSyncFallbacks_;}
    std::size_t audioAvailable()const{return mikey_.pendingAudio();}
    std::size_t readAudio(int16_t* data,std::size_t samples){return mikey_.readAudio(data,samples);}
    std::size_t stereoAvailable()const{return mikey_.stereoPcm.size();}
    std::size_t readStereo(int16_t* data,std::size_t frames){return mikey_.readStereo(data,frames);}
private:
    void stateFields(StateCodec&);
    uint32_t mediaIdentity()const;
    BootRom bios_;
    Cartridge cartridge_;
    Cpu65SC02 cpu_;
    Mikey mikey_;
    Suzy suzy_;
    CartridgePort port_;
    MemoryBus bus_;
    Screen screen_;
    Timers timers_;
    ComLynx link_;
    InputState input_;
    bool paused_=false;
    uint64_t capturedLines_=0,completedFrames_=0,completedSpriteJobs_=0;
    uint32_t lineCursor_=0;
    uint32_t scanlinePhase_=0; // linked Timer2 overscan phase
    uint16_t activeDisplayAddress_=0; // DMA latch: DISPADR changes at frame reload
    bool displayAddressValid_=false;
    uint64_t observedHblank_=0,observedVblank_=0;
    uint64_t lcdBusHoldUntil_=0,lcdCpuWaitTicks_=0,lcdSpriteWaitTicks_=0;
    struct LcdScanout {
        bool active=false,prefetchValid=false,flip=false,fourBit=true;
        unsigned row=0,visibleLines=0,pixel=0,fetch=0,prefetchRow=0;
        uint16_t address=0,prefetchAddress=0;
        uint8_t prefetchControl=0;
        uint64_t nextPixel=UINT64_MAX,nextFetch=UINT64_MAX;
        std::array<uint8_t,160> pens{};
        std::array<uint8_t,16> prefetch{};
    } lcd_;
    // Scheduled Suzy DMA fetches the current SCB when it owns the bus and
    // then fetches/decodes subsequent compressed source rows only after
    // previous-row memory transactions have committed. Bitmap nibble merges
    // and collision probes execute against live RAM at each write event.
    struct SpriteDmaState {
        uint16_t scb=0, hsize=0, vsize=0, stretch=0, tilt=0;
        std::array<uint16_t,256> visited{};
        unsigned visitedCount=0;
        bool valid=true;
        // Scheduled Suzy DMA now fetches and paints one compressed source
        // line at a time. SCB sizing/geometry survives between line grants.
        struct RowState {
            bool active=false,everon=false,anyOnScreen=false;
            bool canDetectCollision=false,canWriteCollision=false;
            uint16_t currentScb=0,nextScb=0,line=0,x=0,y=0;
            uint16_t videoBase=0,collisionBase=0,collisionOffset=0,hoff=0,voff=0;
            uint16_t activeHsize=0,activeVsize=0,tiltAccum=0;
            int32_t tiltPosition=0;
            unsigned quadrant=0,sourceY=0,sourceLines=0;
            uint32_t verticalAcc=0;
            uint8_t ctl0=0,ctl1=0,sprcoll=0,spriteType=0,bpp=0;
            uint8_t highestCollision=0;
        } row;
    } spriteState_;
    std::vector<MemoryBus::RamWrite> spriteDmaWrites_;
    std::size_t spriteDmaCursor_=0;
    uint64_t spriteDmaElapsed_=0;
    uint64_t spriteDmaTotal_=0;
    uint64_t spriteDmaStartupRemaining_=0;
    uint32_t frameCycleDebt_=0;
    bool lcdBusContention_=false;
    uint64_t masterTicksElapsed_=0;
    unsigned spriteMasterRemainder_=0;
    uint64_t frameSyncFallbacks_=0;
    SpriteDmaState initialSpriteState() const;
    SpriteReport renderSpriteSlice(SpriteDmaState& state);
    SpriteReport renderSpriteRowSlice(SpriteDmaState& state);
    void stageNextSprite();
    void finishSpriteDma();
    void advanceSpriteDma(uint64_t cycles);
    void cancelSpriteDmaIfStopped();
    void captureDisplayLine();
    void onHorizontalBlank();
    void serviceLcdEvents();
    void fetchLcdGroup(unsigned row,unsigned group,uint8_t* pens);
    bool timedLcd() const;
    void startSpriteIfReady();
    void reconcileBusGrant();
    void advanceMasterTicks(uint64_t ticks,bool cpuExecuting);
};
std::filesystem::path applicationDataDirectory();
std::filesystem::path persistedBootRomPath();
std::filesystem::path inputConfigPath();
Result persistBootRom(const std::filesystem::path& source,const std::filesystem::path& dest);
} // namespace cipherlynx
