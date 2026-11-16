#include "CipherLynxCore.hpp"
#include "CartridgeArchive.hpp"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <system_error>

namespace cipherlynx {
namespace fs = std::filesystem;

const char* buttonName(Button b) {
    switch (b) {
        case Button::Up: return "Up";
        case Button::Down: return "Down";
        case Button::Left: return "Left";
        case Button::Right: return "Right";
        case Button::A: return "A";
        case Button::B: return "B";
        case Button::Option1: return "Option 1";
        case Button::Option2: return "Option 2";
        case Button::Pause: return "Pause";
        default: return "Unknown";
    }
}

Result BootRom::load(const fs::path& path) {
    std::error_code ec;
    if (!fs::is_regular_file(path, ec) || fs::file_size(path, ec) != kBootRomSize)
        return Result::failure("The Lynx BIOS must be a 512-byte uncompressed boot ROM (usually lynxboot.img).");
    std::ifstream f(path, std::ios::binary);
    std::array<uint8_t, kBootRomSize> candidate{};
    if (!f.read(reinterpret_cast<char*>(candidate.data()), candidate.size()))
        return Result::failure("Could not read the selected BIOS file.");
    bytes_ = candidate; valid_ = true;
    return Result::success("Lynx BIOS loaded (512 bytes).");
}

static uint16_t u16(const std::vector<uint8_t>& v, std::size_t offset) {
    return static_cast<uint16_t>(v[offset] | (static_cast<unsigned>(v[offset+1]) << 8));
}
static std::string asciiField(const std::vector<uint8_t>& v, std::size_t offset, std::size_t maxCount) {
    std::string result;
    for (std::size_t i=0; i<maxCount && v[offset+i]; ++i) {
        uint8_t c = v[offset+i];
        result += (c >= 32 && c < 127) ? static_cast<char>(c) : '?';
    }
    return result;
}
Result Cartridge::load(const fs::path& path) {
    std::vector<uint8_t> raw;
    std::string selectedEntry;
    Result read=readCartridgeImage(path,raw,selectedEntry);
    if (!read.ok) return read;
    CartridgeHeader parsed;
    const bool lnx = raw.size() >= 4 && raw[0]=='L' && raw[1]=='Y' && raw[2]=='N' && raw[3]=='X';
    if (lnx) {
        if (raw.size() <= kLnxHeaderSize)
            return Result::failure("LNX header is present but the cartridge body is missing.");
        parsed.hasLnxHeader = true;
        parsed.pageSize0 = u16(raw,4); parsed.pageSize1 = u16(raw,6); parsed.version = u16(raw,8);
        parsed.name = asciiField(raw,10,32);
        parsed.manufacturer = asciiField(raw,42,16);
        parsed.rotation = raw[58]; parsed.audioIn = raw[59]; parsed.eepromFlags = raw[60];
        raw.erase(raw.begin(), raw.begin()+kLnxHeaderSize);
    }
    // Raw/LYX images lack reliable self-description. Mapper behavior is future work.
    bytes_ = std::move(raw); header_ = std::move(parsed); path_ = path;
    return Result::success(std::string("Cartridge image loaded (format: ") + (lnx ? "LNX" : "raw/LYX") +
        (selectedEntry.empty() ? ")." : ", from ZIP entry: " + selectedEntry + ")."));
}
void Cartridge::clear() { bytes_.clear(); header_={}; path_.clear(); }

void Screen::reset() { pixels.fill(0xFF000000u); }
void MemoryBus::connect(const BootRom* boot,Mikey* mikey,Suzy* suzy,const InputState* input,CartridgePort* port) {
    boot_=boot; mikey_=mikey; suzy_=suzy; input_=input; port_=port;
}
void MemoryBus::reset() {ram_.fill(0);mapctl_=0;staging_=stagingOverflow_=false;stagedWrites_.clear();}
void MemoryBus::beginStagedWrites(){
    stagedRam_=ram_;stagedWrites_.clear();stagingOverflow_=false;staging_=true;
}
std::vector<MemoryBus::RamWrite> MemoryBus::endStagedWrites(bool& overflow){
    overflow=stagingOverflow_;staging_=false;
    return std::move(stagedWrites_);
}
uint8_t MemoryBus::read(uint16_t address) const {
    if (address==0xFFF9) return mapctl_;
    if (address>=0xFC00 && address<=0xFCFF && !(mapctl_&1) && suzy_) {
        if (input_ && address==0xFCB0) {
            uint8_t bits=0;
            const uint8_t masks[kButtonCount]={0x80,0x40,0x20,0x10,0x01,0x02,0x08,0x04,0x00};
            for (std::size_t i=0;i<kButtonCount;++i)
                if(input_->held[i]) bits=static_cast<uint8_t>(bits|masks[i]);
            return bits;
        }
        if (input_ && address==0xFCB1)
            return static_cast<uint8_t>(0x06|(input_->get(Button::Pause)?0x01:0));
        if(port_ && (address==0xFCB2 || address==0xFCB3))
            return port_->readBank(address-0xFCB2);
        return suzy_->read(static_cast<uint8_t>(address));
    }
    if (address>=0xFD00 && address<=0xFDFF && !(mapctl_&2) && mikey_)
        return mikey_->read(static_cast<uint8_t>(address));
    if (address>=0xFE00 && address<=0xFFF7 && !(mapctl_&4) && boot_ && boot_->present())
        return boot_->bytes()[address-0xFE00];
    if (address>=0xFFFA && !(mapctl_&8) && boot_ && boot_->present())
        return boot_->bytes()[address-0xFE00];
    if (address==0xFFF8 && boot_ && boot_->present()) return boot_->bytes()[0x1F8];
    return ram_[address];
}
void MemoryBus::write(uint16_t address,uint8_t value) {
    if (address==0xFFF9) {mapctl_=value;return;}
    if (address>=0xFC00 && address<=0xFCFF && !(mapctl_&1) && suzy_) {
        if(port_ && (address==0xFCB2 || address==0xFCB3))
            port_->writeBank(address-0xFCB2,value);
        suzy_->write(static_cast<uint8_t>(address),value);
        return;
    }
    if (address>=0xFD00 && address<=0xFDFF && !(mapctl_&2) && mikey_) {
        mikey_->write(static_cast<uint8_t>(address),value);
        if(port_ && address==0xFD87) port_->writeControl(value);
        if(port_ && (address==0xFD8A || address==0xFD8B))
            port_->writeData(mikey_->read(0x8B),mikey_->read(0x8A));
        return;
    }
    if (address>=0xFE00 && address<=0xFFF7 && !(mapctl_&4)) return;
    if (address>=0xFFFA && !(mapctl_&8)) return;
    if (address==0xFFF8) return;
    ram_[address]=value;
}
Machine::Machine() {port_.connect(&cartridge_);bus_.connect(&bios_,&mikey_,&suzy_,&input_,&port_);reset();}
Result Machine::loadBios(const fs::path& file) { Result result = bios_.load(file); if (result.ok) reset(); return result; }
Result Machine::loadCartridge(const fs::path& file) {
    if (!bios_.present()) return Result::failure("Load the 512-byte Atari Lynx BIOS first (File > Load Lynx BIOS).");
    Result result = cartridge_.load(file); if (result.ok) reset(); return result;
}
void Machine::reset() {
    mikey_.reset(); suzy_.reset(); port_.reset(); bus_.reset(); cpu_.reset(bus_); screen_.reset(); timers_.reset(); link_.reset(); input_.clear();
    capturedLines_=completedFrames_=completedSpriteJobs_=0;lineCursor_=scanlinePhase_=0;
    spriteState_={};spriteDmaWrites_.clear();spriteDmaCursor_=0;spriteDmaElapsed_=spriteDmaTotal_=spriteDmaStartupRemaining_=0;frameCycleDebt_=0;frameSyncFallbacks_=0;
    activeDisplayAddress_=0;displayAddressValid_=false;
}
unsigned Machine::debugStep() {
    cancelSpriteDmaIfStopped();
    if(cpu_.stopped)return 0;
    // FD91 CPUSLEEP is a Mikey bus relinquish, not an executable opcode.
    // Advance peripheral time while Suzy owns the bus, and never run the CPU.
    startSpriteIfReady();
    if(mikey_.cpuBusRequested){
        if(suzy_.spriteStarted){
            const unsigned chunk=static_cast<unsigned>(std::min<uint64_t>(suzy_.spriteTicksRemaining,64));
            debugAdvanceCycles(std::max(1u,chunk));
            return std::max(1u,chunk);
        }
        // SUZYBUSEN can be off: hardware bus handshake is pending.
        debugAdvanceCycles(4);return 4;
    }
    unsigned irqCycles=0;
    // WAI resumes on an interrupt request even when the I flag masks vectoring.
    // If unmasked, account for the 7-cycle interrupt entry separately.
    if(mikey_.irqPending() && (cpu_.waiting || !(cpu_.p & 0x04))){
        const uint64_t before=cpu_.ticks;
        cpu_.interrupt(bus_,false);
        irqCycles=static_cast<unsigned>(cpu_.ticks-before);
    }
    // A real 65C02 WAI parks the CPU, not the entire hardware clock.
    // Advance Mikey/Suzy while waiting, allowing a timer IRQ to awaken it.
    if(cpu_.waiting && !irqCycles){
        debugAdvanceCycles(4);
        return 4;
    }
    const unsigned instructionCycles=cpu_.step(bus_);
    const unsigned total=irqCycles+instructionCycles;
    if(total)debugAdvanceCycles(total);
    return total;
}
void Machine::startSpriteIfReady() {
    if(suzy_.spriteStarted || !(suzy_.registers[0x91]&1) ||
       !(suzy_.registers[0x90]&1) || !mikey_.cpuBusRequested) return;
    spriteState_=initialSpriteState();
    // Observe bus acquisition before fetching the first SCB. The 24-cycle
    // settling latency is still an estimate; a full 16 MHz bus sequencer is
    // required for accurate individual header-fetch timestamps.
    suzy_.spriteStarted=true;
    spriteDmaStartupRemaining_=24;
    suzy_.spriteTicksRemaining=spriteDmaStartupRemaining_;
}
void Machine::stageNextSprite(){
    spriteDmaWrites_.clear();spriteDmaCursor_=0;spriteDmaElapsed_=spriteDmaTotal_=0;
    if(!spriteState_.valid || (!spriteState_.row.active &&
       ((spriteState_.scb&0xFF00)==0 || spriteState_.visitedCount>=256))){
       finishSpriteDma();return;
    }
    bus_.beginStagedWrites();
    const auto painted=renderSpriteRowSlice(spriteState_);
    bool overflow=false;
    spriteDmaWrites_=bus_.endStagedWrites(overflow);
    if(overflow || !painted.supported){
        // Never publish a truncated/unsupported shadow-RAM transfer.
        spriteDmaWrites_.clear();spriteState_.valid=false;
        finishSpriteDma();return;
    }
    // SCB-header, compressed-row and read/modify/write transaction budgets.
    // These nominal CPU-cycle costs remain estimates, NOT 16 MHz bus grants;
    // each compressed source row is decoded just before its scheduled phase.
    spriteDmaTotal_=std::max<uint64_t>(1,std::min<uint64_t>(500000u,
        uint64_t(painted.sprites)*24u +
        uint64_t(painted.lines)*8u + uint64_t(spriteDmaWrites_.size())*2u));
    suzy_.spriteTicksRemaining=spriteDmaTotal_;
    suzy_.spriteStarted=true;
}
void Machine::finishSpriteDma(){
    spriteDmaWrites_.clear();spriteDmaCursor_=0;
    spriteDmaElapsed_=spriteDmaTotal_=spriteDmaStartupRemaining_=0;
    suzy_.spriteStarted=false;
    suzy_.spriteTicksRemaining=0;
    suzy_.registers[0x91]&=static_cast<uint8_t>(~1u);
    mikey_.cpuBusRequested=false;
    ++completedSpriteJobs_;
}
void Machine::cancelSpriteDmaIfStopped(){
    if((spriteDmaTotal_ || spriteDmaStartupRemaining_) && !(suzy_.registers[0x91]&1)){
        // An explicit SPRGO=0 is a cancellation, not a completed sprite job.
        spriteDmaWrites_.clear();spriteDmaCursor_=0;
        spriteDmaElapsed_=spriteDmaTotal_=spriteDmaStartupRemaining_=0;
        suzy_.spriteStarted=false;
        suzy_.spriteTicksRemaining=0;
        mikey_.cpuBusRequested=false;
    }
}
void Machine::advanceSpriteDma(uint64_t cycles){
    cancelSpriteDmaIfStopped();
    // One caller advance can cross several SCB boundaries. Consume remaining
    // time instead of discarding spare cycles after a source-row/SCB phase:
    // this makes bulk and single-cycle callers choose the same RAM read/write
    // ordering at their boundaries.
    while(cycles && suzy_.spriteStarted && (suzy_.registers[0x90]&1)){
        if(spriteDmaStartupRemaining_){
            const uint64_t step=std::min(cycles,spriteDmaStartupRemaining_);
            spriteDmaStartupRemaining_-=step;
            cycles-=step;
            suzy_.spriteTicksRemaining=spriteDmaStartupRemaining_;
            if(!spriteDmaStartupRemaining_)stageNextSprite();
            continue;
        }
        const uint64_t remaining=spriteDmaTotal_-spriteDmaElapsed_;
        if(!remaining){finishSpriteDma();break;}
        const uint64_t step=std::min(cycles,remaining);
        spriteDmaElapsed_+=step;
        cycles-=step;
        const uint64_t usable=std::max<uint64_t>(1,spriteDmaTotal_);
        const uint64_t progressed=spriteDmaElapsed_;
        const std::size_t target=static_cast<std::size_t>(std::min<uint64_t>(
            spriteDmaWrites_.size(),progressed*spriteDmaWrites_.size()/usable));
        while(spriteDmaCursor_<target){
            const auto& write=spriteDmaWrites_[spriteDmaCursor_++];
            if(write.collisionProbe){
                const uint8_t old=bus_.peekRam(write.address);
                const uint8_t previous=(write.mask==0x0F)?(old&15):(old>>4);
                spriteState_.row.highestCollision=std::max(spriteState_.row.highestCollision,previous);
            }
            bus_.commitRamWrite(write);
        }
        suzy_.spriteTicksRemaining=spriteDmaTotal_-spriteDmaElapsed_;
        if(!suzy_.spriteTicksRemaining){
            while(spriteDmaCursor_<spriteDmaWrites_.size()){
                const auto& write=spriteDmaWrites_[spriteDmaCursor_++];
                if(write.collisionProbe){
                    const uint8_t old=bus_.peekRam(write.address);
                    const uint8_t previous=(write.mask==0x0F)?(old&15):(old>>4);
                    spriteState_.row.highestCollision=std::max(spriteState_.row.highestCollision,previous);
                }
                bus_.commitRamWrite(write);
            }
            if(!spriteState_.row.active && (
                (suzy_.registers[0x92]&0x02) || (spriteState_.scb&0xFF00)==0 ||
                !spriteState_.valid || spriteState_.visitedCount>=256))
                finishSpriteDma();
            else stageNextSprite();
        }
    }
}
void Machine::captureDisplayLine() {
    const uint8_t control=mikey_.read(0x92);
    // Bit 0 enables DMA, bit 3 selects the colour LCD; bit 2 chooses
    // 4/2-bpp and bit 1 reverses the scan direction.
    if((control&0x09)!=0x09){lineCursor_=scanlinePhase_=0;displayAddressValid_=false;return;}
    const auto backupAddress=[&](){return static_cast<uint16_t>(
        (mikey_.read(0x94)|(unsigned(mikey_.read(0x95))<<8))&0xFFFCu);};
    if(!displayAddressValid_){activeDisplayAddress_=backupAddress();displayAddressValid_=true;}
    const bool timer2Linked=(mikey_.read(0x09)&0x1F)==0x1F;
    const unsigned frameLines=timer2Linked?unsigned(mikey_.read(0x08))+1u:unsigned(kScreenHeight);
    const unsigned activeLines=std::min<unsigned>(kScreenHeight,frameLines);
    if(timer2Linked && scanlinePhase_>=activeLines){
        // Hardware reloads the video DMA start address on the *third*
        // blanking line, rather than taking writes on every scanline.
        if(scanlinePhase_==activeLines+2)activeDisplayAddress_=backupAddress();
        if(++scanlinePhase_>=frameLines){scanlinePhase_=lineCursor_=0;++completedFrames_;}
        return;
    }
    std::array<uint32_t,16> palette{};
    for(unsigned pen=0;pen<16;++pen){
        const uint8_t green=mikey_.read(static_cast<uint8_t>(0xA0+pen))&15;
        const uint8_t br=mikey_.read(static_cast<uint8_t>(0xB0+pen));
        palette[pen]=0xFF000000u | ((uint32_t(br&15)*17u)<<16) | ((uint32_t(green)*17u)<<8) | (uint32_t(br>>4)*17u);
    }
    const unsigned row=timer2Linked?scanlinePhase_:lineCursor_;
    const bool flip=(control&0x02)!=0;
    const bool fourBit=(control&0x04)!=0;
    const unsigned bytesPerLine=fourBit?80u:40u;
    const unsigned pixelsPerByte=fourBit?2u:4u;
    for(unsigned x=0;x<bytesPerLine;++x){
        // Flip mode points DISPADR to the last aligned 4-byte group.
        const uint16_t offset=flip
            ?static_cast<uint16_t>(activeDisplayAddress_+3u-row*bytesPerLine-x)
            :static_cast<uint16_t>(activeDisplayAddress_+row*bytesPerLine+x);
        const uint8_t packed=bus_.peekRam(offset); // physical RAM under MAPCTL
        for(unsigned pixel=0;pixel<pixelsPerByte;++pixel){
            const unsigned index=flip?pixelsPerByte-1-pixel:pixel;
            const unsigned shift=(pixelsPerByte-1-index)*(fourBit?4u:2u);
            const unsigned pen=(packed>>shift)&(fourBit?15u:3u);
            screen_.pixels[row*kScreenWidth+x*pixelsPerByte+pixel]=palette[pen];
        }
    }
    ++capturedLines_;
    if(timer2Linked){
        ++scanlinePhase_;
        lineCursor_=std::min<unsigned>(scanlinePhase_,kScreenHeight);
        if(scanlinePhase_>=frameLines){scanlinePhase_=lineCursor_=0;++completedFrames_;}
    }else if(++lineCursor_==kScreenHeight){
        lineCursor_=0;++completedFrames_;
        activeDisplayAddress_=backupAddress();
    }
}
void Machine::debugAdvanceCycles(uint64_t cycles) {
    cancelSpriteDmaIfStopped();
    startSpriteIfReady();
    // Bounded chunks place memory snapshots close to timer events, even for
    // callers issuing a large diagnostic time advance. 1-4 CPU cycles ≈ one
    // base Mikey prescaler quantum. This is not a full bus-clock scheduler.
    while(cycles){
        const auto chunk=std::min<uint64_t>(cycles,4);
        cycles-=chunk;
        const uint64_t prior=mikey_.horizontalBlankCount;
        mikey_.advanceCpuCycles(chunk);
        suzy_.advanceCpuCycles(chunk);
        advanceSpriteDma(chunk);
        for(uint64_t n=prior;n<mikey_.horizontalBlankCount;++n)captureDisplayLine();
    }
}
Machine::BudgetReport Machine::debugRunBudget(uint32_t nominalCycles){
    BudgetReport result{};
    const uint64_t startFrames=completedFrames_;
    // One million quantum limit protects the C API from zero-time loops.
    // The last CPU opcode can cross the budget by a few nominal cycles.
    while(result.cycles<nominalCycles && result.steps<1000000u && !paused_){
        const unsigned cycles=debugStep();
        if(!cycles)break;
        result.cycles+=cycles;
        ++result.steps;
    }
    result.newFrames=completedFrames_-startFrames;
    result.pc=cpu_.pc;
    result.cpuStopped=cpu_.stopped;
    return result;
}
Machine::TraceReport Machine::debugRunInstructions(uint64_t limit) {
    TraceReport r;
    // Defensive cap: caller may repeat for deeper diagnostics.
    limit=std::min<uint64_t>(limit,1000000);
    for(uint64_t i=0;i<limit;++i) {
        unsigned cycles=debugStep();
        if(!cycles)break;
        ++r.executed;r.cycles+=cycles;
    }
    r.pc=cpu_.pc;r.halted=cpu_.stopped || cpu_.waiting;
    return r;
}
bool Machine::debugCapture4bpp() {
    // Diagnostic: a single instantaneous 4bpp scan of RAM. This is not a
    // scheduled Mikey LCD DMA engine and does not assert sprite or timer parity.
    const uint8_t display=mikey_.read(0x92);
    if((display&0x0D)!=0x0D)return false;
    const uint16_t start=static_cast<uint16_t>(mikey_.read(0x94)|(unsigned(mikey_.read(0x95))<<8));
    std::array<uint32_t,16> palette{};
    for(unsigned pen=0;pen<16;++pen) {
        const uint8_t green=mikey_.read(static_cast<uint8_t>(0xA0+pen))&15;
        const uint8_t br=mikey_.read(static_cast<uint8_t>(0xB0+pen));
        const uint32_t red=(br&15)*17u, blue=(br>>4)*17u;
        palette[pen]=0xFF000000u | (red<<16) | (uint32_t(green)*17u<<8) | blue;
    }
    for(unsigned i=0;i<kScreenWidth*kScreenHeight/2;++i) {
        // LCD fetches from physical DRAM, even when CPU MAPCTL overlays it.
        const uint8_t packed=bus_.peekRam(static_cast<uint16_t>(start+i));
        screen_.pixels[2*i]=palette[packed>>4];
        screen_.pixels[2*i+1]=palette[packed&15];
    }
    return true;
}
ExecutionStatus Machine::frame() {
    if(!bios_.present())return ExecutionStatus::NoBios;
    if(!cartridge_.present())return ExecutionStatus::NoCartridge;
    if(paused_)return ExecutionStatus::Rendered;
    // When the game has configured Mikey Timer 0 -> linked Timer 2 and LCD
    // DMA, synchronize presentation to the *actual emulated display event*,
    // not a fixed number of CPU instructions. Interrupt frequency, alternate
    // reloads and DMA may yield variable frame lengths. Still not a precise
    // 16 MHz bus arbitration model.
    const bool linked=(mikey_.read(0x01)&0x08) &&
                      ((mikey_.read(0x09)&0x1F)==0x1F) &&
                      (mikey_.read(0x92)&0x01);
    if(linked){
        const uint64_t before=completedFrames_;
        uint32_t consumed=0;
        uint32_t steps=0;
        // Hard watchdog also protects games which shut off timer 0 while the
        // frame is being rendered. Falls back rather than blocking the GUI.
        while(completedFrames_==before && consumed<200000 && steps<200000){
            const unsigned n=debugStep();
            if(!n)break;
            consumed+=n;
            ++steps;
        }
        if(completedFrames_!=before){frameCycleDebt_=0;return ExecutionStatus::Rendered;}
        ++frameSyncFallbacks_;
        frameCycleDebt_=0;
        return ExecutionStatus::Rendered;
    }
    // Boot-loader / LCD-disabled fallback; this is intentionally approximate
    // because no real display event has yet been configured by software.
    constexpr uint32_t nominalCyclesPer60Hz=66667;
    const auto budget=nominalCyclesPer60Hz-frameCycleDebt_;
    const auto run=debugRunBudget(budget);
    frameCycleDebt_=run.cycles>budget?static_cast<uint32_t>(run.cycles-budget):0;
    return ExecutionStatus::Rendered;
}

fs::path applicationDataDirectory() {
    const char* xdg = std::getenv("XDG_DATA_HOME");
    if (xdg && *xdg) return fs::path(xdg)/"HodgkinsStudios"/"CipherLynx";
    const char* home = std::getenv("HOME");
    if (home && *home) return fs::path(home)/".local"/"share"/"HodgkinsStudios"/"CipherLynx";
    return fs::temp_directory_path()/"HodgkinsStudios"/"CipherLynx";
}
fs::path persistedBootRomPath() { return applicationDataDirectory()/"lynxboot.img"; }
fs::path inputConfigPath() { return applicationDataDirectory()/"input.cfg"; }
Result persistBootRom(const fs::path& source, const fs::path& dest) {
    BootRom check;
    auto result = check.load(source);
    if (!result.ok) return result;
    std::error_code ec;
    fs::create_directories(dest.parent_path(), ec);
    if (ec) return Result::failure("Cannot create application data directory: " + ec.message());
    // Generate a destination-side temporary file, then replace via rename.
    auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
    fs::path temp = dest;
    temp += ".tmp." + std::to_string(tick);
    fs::copy_file(source, temp, fs::copy_options::none, ec);
    if (ec) return Result::failure("Unable to copy BIOS: " + ec.message());
    // Verify copied bytes before committing.
    BootRom copied;
    if (!copied.load(temp).ok) { fs::remove(temp,ec); return Result::failure("Copied BIOS verification failed."); }
    fs::rename(temp, dest, ec);
    if (ec) { fs::remove(temp,ec); return Result::failure("Unable to finish BIOS installation: " + ec.message()); }
    return Result::success("BIOS saved to " + dest.string());
}
} // namespace cipherlynx
