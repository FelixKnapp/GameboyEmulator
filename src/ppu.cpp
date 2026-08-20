#include <gameboy.h>

void PPU::request_stat_interrupt(MMU& mmu) 
{
    uint8_t if_reg = mmu.read(0xFF0F);
    mmu.write(0xFF0F, if_reg | (1 << 1)); // Bit 1 = LCD STAT Interrupt
}

void PPU::check_stat_interrupt(MMU& mmu, uint8_t current_mode) {
    uint8_t stat = mmu.read(0xFF41);
    uint8_t ly = mmu.read(0xFF44);
    uint8_t lyc = mmu.read(0xFF45);

    // Bit 2 (LYC == LY Coincidence Flag) 
    if (ly == lyc) {
        stat |= (1 << 2);
    } else {
        stat &= ~(1 << 2);
    }
    mmu.write(0xFF41, stat);

    bool trigger = false;
    if ((current_mode == HBLANK && (stat & (1 << 3))) ||
        (current_mode == VBLANK && (stat & (1 << 4))) ||
        (current_mode == OAM_SEARCH && (stat & (1 << 5))) ||
        ((ly == lyc) && (stat & (1 << 6)))) {
        trigger = true;
    }

    if (trigger && !stat_line_high) {
        request_stat_interrupt(mmu);
    }

    stat_line_high = trigger;
}

void PPU::change_mode(uint8_t new_mode, MMU& mmu) 
{
    this->mode = new_mode;
    
    uint8_t stat = mmu.read(0xFF41);
    stat = (stat & 0xFC) | (new_mode & 0x03);
    mmu.write(0xFF41, stat);

    // check if new mode should activate stat interrupt
    check_stat_interrupt(mmu, new_mode);
}

void PPU::update(int cycles, MMU& mmu) {
    uint8_t lcdc = mmu.read(0xFF40);
    
    if (!(lcdc & 0x80)) {
        mmu.write(0xFF44, 0); 
        ppu_cycles = 0;
        if (this->mode != HBLANK) {
            // manual mode changing to avoid bugs
            this->mode = HBLANK;
            uint8_t stat = mmu.read(0xFF41);
            mmu.write(0xFF41, stat & 0xFC);
        }
        return;
    }

    ppu_cycles += cycles;
    uint8_t ly = mmu.read(0xFF44);

    // Normale rendering
    if (ly < 144) {
        if (ppu_cycles < 80) {
            if (mode != OAM_SEARCH) change_mode(OAM_SEARCH, mmu);
        } 
        else if (ppu_cycles < 80 + 172) {
            if (mode != TRANSFER) change_mode(TRANSFER, mmu);
        } 
        else {
            if (mode != HBLANK) {
                change_mode(HBLANK, mmu);
                render_scanline(mmu);
            }
        }
    }

    if (ppu_cycles >= 456) {
        ppu_cycles -= 456;
        ly++;
        mmu.write(0xFF44, ly);

        if (ly == 144) {
            change_mode(VBLANK, mmu);
            
            // V-Blank Interrupt request
            uint8_t if_reg = mmu.read(0xFF0F);
            mmu.write(0xFF0F, if_reg | (1 << 0));
        } else if (ly > 153) {
            mmu.write(0xFF44, 0); // New Frame
            change_mode(OAM_SEARCH, mmu);
        }

        // LY == LYC Check
        check_stat_interrupt(mmu, mode);
    }
}

void PPU::render_scanline(MMU& mmu) {
    uint8_t ly = mmu.read(0xFF44);
    render_background(mmu, ly);
    render_sprites(mmu, ly);
}

uint32_t PPU::get_color(uint8_t color_id, uint8_t palette_reg) 
{
    uint8_t shade = (palette_reg >> (color_id * 2)) & 0x03;
    switch (shade) {
        #if defined(GREEN)
        case 0: return 0xFFE0E9C4; // Lightest Green
        case 1: return 0xFF9AA57C; // Light Green
        case 2: return 0xFF4B564D; // Dark Green
        case 3: return 0xFF252525; // Darkest Green
        #elif defined(YELLOW)
        case 0: return 0xFFFFF59D; // Lightest Yellow
        case 1: return 0xFFFBC02D; // Light Yellow / Gold
        case 2: return 0xFFF57F17; // Dark Amber
        case 3: return 0xFF4E2600; // Darkest Brown
        #elif defined(BLUE)
        case 0: return 0xFFE0F7FA; // Lightest Ice Blue
        case 1: return 0xFF4DD0E1; // Light Blue
        case 2: return 0xFF00838F; // Dark Teal / Blue
        case 3: return 0xFF00223A; // Darkest Navy Blue
        #elif defined(RED)
        case 0: return 0xFFFFCDD2; // Lightest Pink / Red
        case 1: return 0xFFE53935; // Bright Red
        case 2: return 0xFFB71C1C; // Dark Crimson
        case 3: return 0xFF310000; // Darkest Burgundy
        #else 
        case 0: return 0xFFAEA691; // White 
        case 1: return 0xFF887B6A; // Gray
        case 2: return 0xFF605444; // Darkgray
        case 3: return 0xFF4E3F2A; // Black
        #endif
    }
    return 0xFFFFFFFF;
}

void PPU::render_background(MMU& mmu, uint8_t ly) 
{
    uint8_t lcdc = mmu.read(0xFF40);
    if (!(lcdc & 0x01)) return; // BG deactivated

    uint8_t scy = mmu.read(0xFF42);
    uint8_t scx = mmu.read(0xFF43);
    uint8_t bgp = mmu.read(0xFF47);

    uint16_t tile_map_base = (lcdc & 0x08) ? 0x9C00 : 0x9800;
    bool unsigned_indexing = (lcdc & 0x10);

    uint8_t y_pos = ly + scy;
    uint16_t tile_row = (y_pos / 8) * 32;

    for (int x = 0; x < 160; ++x) {
        uint8_t x_pos = x + scx;
        uint16_t tile_col = x_pos / 8;
        
        uint16_t tile_map_addr = tile_map_base + tile_row + tile_col;
        uint8_t tile_index = mmu.read(tile_map_addr);

        uint16_t tile_data_addr;
        if (unsigned_indexing) {
            tile_data_addr = 0x8000 + (tile_index * 16);
        } else {
            int8_t signed_index = static_cast<int8_t>(tile_index);
            tile_data_addr = 0x8800 + ((signed_index + 128) * 16);
        }

        uint8_t line = (y_pos % 8) * 2;
        uint8_t byte1 = mmu.read(tile_data_addr + line);
        uint8_t byte2 = mmu.read(tile_data_addr + line + 1);

        int bit_index = 7 - (x_pos % 8);
        uint8_t color_id = (((byte2 >> bit_index) & 1) << 1) | ((byte1 >> bit_index) & 1);

        framebuffer[ly][x] = get_color(color_id, bgp);
    }
}

void PPU::render_sprites(MMU& mmu, uint8_t ly) 
{
    uint8_t lcdc = mmu.read(0xFF40);
    if (!(lcdc & 0x02)) return; // Sprites deactivated

    int sprite_height = (lcdc & 0x04) ? 16 : 8;
    uint8_t obp0 = mmu.read(0xFF48);
    uint8_t obp1 = mmu.read(0xFF49);

    for (int i = 0; i < 40; ++i) {
        uint16_t oam_addr = 0xFE00 + (i * 4);
        int sprite_y = mmu.read(oam_addr) - 16;
        int sprite_x = mmu.read(oam_addr + 1) - 8;
        uint8_t tile_index = mmu.read(oam_addr + 2);
        uint8_t attr = mmu.read(oam_addr + 3);

        if (ly >= sprite_y && ly < (sprite_y + sprite_height)) {
            int line = ly - sprite_y;
            if (attr & 0x40) line = sprite_height - 1 - line; // Y-Flip

            uint16_t tile_addr = 0x8000 + (tile_index * 16) + (line * 2);
            uint8_t byte1 = mmu.read(tile_addr);
            uint8_t byte2 = mmu.read(tile_addr + 1);

            for (int x = 0; x < 8; ++x) {
                int pixel_x = sprite_x + x;
                if (pixel_x < 0 || pixel_x >= 160) continue;

                int bit_index = (attr & 0x20) ? x : (7 - x); // X-Flip
                uint8_t color_id = (((byte2 >> bit_index) & 1) << 1) | ((byte1 >> bit_index) & 1);

                if (color_id == 0) continue; // transparent

                uint8_t palette = (attr & 0x10) ? obp1 : obp0;
                framebuffer[ly][pixel_x] = get_color(color_id, palette);
            }
        }
    }
}