#include <gameboy.h>

void PPU::request_stat_interrupt(MMU& mmu) 
{
    uint8_t if_reg = mmu.read(0xFF0F);
    mmu.write(0xFF0F, if_reg | (1 << 1));
}

void PPU::check_stat_interrupt(MMU& mmu, uint8_t current_mode) {
    uint8_t stat = mmu.read(0xFF41);
    uint8_t ly = mmu.read(0xFF44);
    uint8_t lyc = mmu.read(0xFF45);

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

    check_stat_interrupt(mmu, new_mode);
}

void PPU::update(int cycles, MMU& mmu) {
    uint8_t lcdc = mmu.read(0xFF40);
    
    if (!(lcdc & 0x80)) {
        mmu.write_raw_io(0xFF44, 0); 
        ppu_cycles = 0;
        change_mode(HBLANK, mmu);
        return;
    }

    ppu_cycles += cycles;
    uint8_t ly = mmu.read_raw_io(0xFF44);

    if (ly==0) this->window_line_counter = 0;
    if (ly < 144) {
        if (ppu_cycles < 80) {
            if (mode != OAM_SEARCH) change_mode(OAM_SEARCH, mmu);
        } 
        else if (ppu_cycles < 80 + 172) {
            if (mode != TRANSFER) change_mode(TRANSFER, mmu);
        } 
        else {
            if (mode != HBLANK) {
                render_scanline(mmu);
                change_mode(HBLANK, mmu);
            }
        }
    }

    if (ppu_cycles >= 456) {
        ppu_cycles -= 456;
        ly++;
        
        mmu.write_raw_io(0xFF44, ly);

        if (ly == 144) {
            change_mode(VBLANK, mmu);
            uint8_t if_reg = mmu.read(0xFF0F);
            mmu.write(0xFF0F, if_reg | (1 << 0)); 
        } 
        else if (ly > 153) {
            mmu.write_raw_io(0xFF44, 0);
            change_mode(OAM_SEARCH, mmu);
        } 
        else if (ly < 144) {
            change_mode(OAM_SEARCH, mmu);
        }
    }
}

void PPU::render_scanline(MMU& mmu) {
    uint8_t ly = mmu.read(0xFF44);
    render_background(mmu, ly);
    render_window(mmu, ly);
    render_sprites(mmu, ly);
}

uint32_t PPU::get_color(uint8_t color_id, uint8_t palette_reg) 
{
    uint8_t shade = (palette_reg >> (color_id * 2)) & 0x03;
    switch (shade) {
        #if defined(GREEN)
        case 0: return 0xFFE0E9C4;
        case 1: return 0xFF9AA57C;
        case 2: return 0xFF4B564D;
        case 3: return 0xFF252525;
        #elif defined(YELLOW)
        case 0: return 0xFFFFF59D;
        case 1: return 0xFFFBC02D;
        case 2: return 0xFFF57F17;
        case 3: return 0xFF4E2600;
        #elif defined(BLUE)
        case 0: return 0xFFE0F7FA;
        case 1: return 0xFF4DD0E1;
        case 2: return 0xFF00838F;
        case 3: return 0xFF00223A;
        #elif defined(RED)
        case 0: return 0xFFFFCDD2;
        case 1: return 0xFFE53935;
        case 2: return 0xFFB71C1C;
        case 3: return 0xFF310000;
        #else 
        case 0: return 0xFFAEA691;
        case 1: return 0xFF887B6A;
        case 2: return 0xFF605444;
        case 3: return 0xFF4E3F2A;
        #endif
    }
    return 0xFFFFFFFF;
}

void PPU::render_background(MMU& mmu, uint8_t ly) 
{
    uint8_t lcdc = mmu.read(0xFF40);
    if (!(lcdc & 0x01)) return; 

    uint8_t scy = mmu.read(0xFF42);
    uint8_t scx = mmu.read(0xFF43);
    uint8_t bgp = mmu.read(0xFF47);

    uint16_t tile_map_base = (lcdc & 0x08) ? 0x9C00 : 0x9800;
    bool unsigned_addressing = (lcdc & 0x10) != 0;

    uint8_t y_pos = ly + scy;
    uint16_t tile_row = (y_pos / 8) * 32;

    for (int x = 0; x < 160; ++x) {
        uint8_t x_pos = x + scx;
        uint16_t tile_col = x_pos / 8;
        
        uint16_t tile_map_addr = tile_map_base + tile_row + tile_col;
        uint8_t tile_index = mmu.read(tile_map_addr);

        uint16_t tile_data_addr;
        if (unsigned_addressing) {
            tile_data_addr = 0x8000 + (tile_index * 16);
        } else {
            int8_t signed_index = static_cast<int8_t>(tile_index);
            tile_data_addr = 0x9000 + (signed_index * 16);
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
    if (!(lcdc & 0x02)) return;

    int sprite_height = (lcdc & 0x04) ? 16 : 8;
    uint8_t obp0 = mmu.read(0xFF48);
    uint8_t obp1 = mmu.read(0xFF49);

    for (int i = 0; i < 40; ++i) {
        uint16_t oam_addr = 0xFE00 + (i * 4);
        int sprite_y = mmu.read(oam_addr) - 16;
        int sprite_x = mmu.read(oam_addr + 1) - 8;
        uint8_t tile_index = mmu.read(oam_addr + 2);
        uint8_t attr = mmu.read(oam_addr + 3);

        if (sprite_height == 16) {
            tile_index &= 0xFE;
        }

        if (ly >= sprite_y && ly < (sprite_y + sprite_height)) {
            int line = ly - sprite_y;
            if (attr & 0x40) line = sprite_height - 1 - line;

            uint16_t tile_addr = 0x8000 + (tile_index * 16) + (line * 2);
            uint8_t byte1 = mmu.read(tile_addr);
            uint8_t byte2 = mmu.read(tile_addr + 1);

            for (int x = 0; x < 8; ++x) {
                int pixel_x = sprite_x + x;
                if (pixel_x < 0 || pixel_x >= 160) continue;

                int bit_index = (attr & 0x20) ? x : (7 - x);
                uint8_t color_id = (((byte2 >> bit_index) & 1) << 1) | ((byte1 >> bit_index) & 1);

                if (color_id == 0) continue;

                uint8_t palette = (attr & 0x10) ? obp1 : obp0;
                framebuffer[ly][pixel_x] = get_color(color_id, palette);
            }
        }
    }
}

void PPU::render_window(MMU& mmu, uint8_t ly) {
    uint8_t lcdc = mmu.read(0xFF40);
    uint8_t wy = mmu.read(0xFF4A);
    uint8_t wx = mmu.read(0xFF4B);

    if (!(lcdc & 0x20) || wy > ly) return;

    int win_x = (int)wx - 7;
    if (win_x >= 160) return;

    uint16_t tile_map = (lcdc & 0x40) ? 0x9C00 : 0x9800;
    bool unsigned_addressing = (lcdc & 0x10) != 0;

    uint8_t window_y = window_line_counter;
    uint8_t tile_row = window_y / 8;
    uint8_t tile_y = window_y % 8;

    for (int x = 0; x < 160; ++x) {
        if (x < win_x) continue;

        uint8_t window_x = x - win_x;
        uint8_t tile_col = window_x / 8;
        uint8_t tile_x = window_x % 8;

        uint16_t map_address = tile_map + (tile_row * 32) + tile_col;
        uint8_t tile_id = mmu.read(map_address);

        uint16_t tile_data_addr;
        if (unsigned_addressing) {
            tile_data_addr = 0x8000 + (tile_id * 16);
        } else {
            tile_data_addr = 0x9000 + ((int8_t)tile_id * 16);
        }

        uint8_t byte1 = mmu.read(tile_data_addr + (tile_y * 2));
        uint8_t byte2 = mmu.read(tile_data_addr + (tile_y * 2) + 1);

        int bit_index = 7 - tile_x;
        uint8_t color_num = ((byte2 >> bit_index) & 1) << 1 | ((byte1 >> bit_index) & 1);

        uint8_t palette = mmu.read(0xFF47);
        uint8_t color = (palette >> (color_num * 2)) & 0x03;

        framebuffer[ly][x] = color;
    }

    window_line_counter++;
}