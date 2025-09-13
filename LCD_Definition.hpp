#ifndef HD44780_I2C
#define HD44780_I2C
#include "hardware/i2c.h"
#include "pico/stdlib.h"
#include <iostream>
#include <array>

using std::cout, std::array;

/**
 * HLF8574T I2C Expander bits needed to be included in the data sent to the LCD.
 */
namespace HLF8574T{
    constexpr uint8_t Backlight = 0x08; // Backlight bit
    constexpr uint8_t Enable = 0x04;    // Enable bit
    constexpr uint8_t ReadWrite = 0x02; // Read/Write bit
    constexpr uint8_t RegisterSelect = 0x01; // Register select bit 1: Data, 0: Instructions
    constexpr int ShiftLeftAmount = 4; //Shift 4 bits to the left
    constexpr uint8_t MaskToGetUpperBits = 0xF0;
    constexpr uint8_t MaskToGetLowerBits = 0x0F;
}

/**
 * LCD Commands
 * These bits must be shifted to the left by 4 as I'm using an i2c expander
 * with only 4 usable pins for sending data to the LCD.
 * //Copied from HD44780U Hitachi datasheet page 23
 * 2. Function set:
 *  DL = 1; 8-bit interface data
 *  N = 0; 1-line display
 *  F = 0; 5 × 8 dot character font
 * 3. Display on/off control:
 *  D = 0; Display off
 *  C = 0; Cursor off
 *  B = 0; Blinking off
 * 4. Entry mode set:
 *  I/D = 1; Increment
 *  S = 0; No shift
 */
namespace LCD{
    /**
     * Instructions for LCD in its raw form, without accounting for I2C expander used with its mappings
     */
    namespace Instructions{
        /**
        * Refer page 24 of HD44780U Hitachi datasheet
        * Instructions RS RW DB7 DB6 DB5 DB4 DB3 DB2 DB1 DB0
        */
        /* Clear Display 0 0 0 0 0 0 0 0 0 1 */
        constexpr uint8_t ClearDisplay{0x01};

        /* Return Home 0 0 0 0 0 0 0 0 1 _ */
        constexpr uint8_t ReturnHome{0x02};

        /* Entry Mode Set 0 0 0 0 0 0 0 1 I/D S */
        constexpr uint8_t EntryModeSet{0x06}; //I/D = 1(I, Increment), S=0

        /* Display on/off control 0 0 0 0 0 0 1 D C B */
        constexpr uint8_t DisplayOnControl{0x0E}; //D = 1, C = 1, B = 0
        constexpr uint8_t DisplayOffControl{0x08}; //D = 0, C = 0, B = 0

        /* Cursor or display shift 0 0 0 0 0 0 1 S/C R/l _ _ */
        constexpr uint8_t DisplayShiftRight{0x1C}; // S/C = 1 (S), R/L = 1 (R)
        constexpr uint8_t DisplayShiftLeft {0x18}; // S/C = 1 (S), R/L = 0 (L)
        constexpr uint8_t CursorMoveRight  {0x14};  // S/C = 0 (C), R/L = 1 (R)
        constexpr uint8_t CursorMoveLeft   {0x10};  // S/C = 0 (C), R/L = 0 (L)

        /* Function set 0 0 0 0 1 DL N F — — */
        constexpr uint8_t FunctionSet8BitDispLine1{0x30}; //DL = 1 (8 Bit), N = 0 (1 Disp Line), F = 0 (5 X 8 DOT CHAR FONT)
        constexpr uint8_t FunctionSet4BitDispLine1{0x20}; //DL = 0 (8 Bit), N = 0 (1 Disp Line), F = 0 (5 X 8 DOT CHAR FONT)
        constexpr uint8_t FunctionSet8BitDispLine2{0x38}; //DL = 1 (8 Bit), N = 1 (2 Disp Line), F = 0 (5 X 8 DOT CHAR FONT)
        constexpr uint8_t FunctionSet4BitDispLine2{0x28}; //DL = 0 (8 Bit), N = 1 (2 Disp Line), F = 0 (5 X 8 DOT CHAR FONT)

        /* Set CGRAM address 0 0 0 1 ACG ACG ACG ACG ACG ACG */

        /* Set DDRAM address 0 0 1 ADD ADD ADD ADD ADD ADD ADD */
        constexpr uint8_t SetCurrentLine1{0x80};
        constexpr uint8_t SetCurrentLine2{0xC0};
    }
    /**
     * Execution of Instructions for LCD with accounting for I2C expander used with its mappings
     * Instructions other than init are split into two halves, upper and lower part of the instruction for 4 bit mode
     * Mask bits are used to obtain upper and lower
     * Lower bits are shifted to the left by 4 bits to become upper bits due to how I2C expander is mapped
     */
    namespace I2C{
        array<uint8_t, 4> InstructionsToBuffer(uint8_t instruction){
            return {
                //Upper Part
                static_cast<uint8_t>((instruction & HLF8574T::MaskToGetUpperBits) | HLF8574T::Enable | HLF8574T::Backlight),
                static_cast<uint8_t>((instruction & HLF8574T::MaskToGetUpperBits) | HLF8574T::Backlight),
                //Lower Part
                static_cast<uint8_t>(((instruction & HLF8574T::MaskToGetLowerBits) << HLF8574T::ShiftLeftAmount) | HLF8574T::Enable | HLF8574T::Backlight),
                static_cast<uint8_t>(((instruction & HLF8574T::MaskToGetLowerBits) << HLF8574T::ShiftLeftAmount) | HLF8574T::Backlight)
            };
        }
        int InitLCD4BitMode(i2c_inst_t *i2c, int lcd_address){
            array<uint8_t, 2> buffer = {
                //Upper Part Only
                static_cast<uint8_t>((Instructions::FunctionSet4BitDispLine1 & HLF8574T::MaskToGetUpperBits) | HLF8574T::Enable | HLF8574T::Backlight),
                static_cast<uint8_t>((Instructions::FunctionSet4BitDispLine1 & HLF8574T::MaskToGetUpperBits) | HLF8574T::Backlight)
            };
            cout << "\nInitLCD4BitMode\n";
            int result = i2c_write_blocking(i2c, lcd_address, buffer.data(), buffer.size(), false);
            cout << "\n Write Status: " << result << "\n";
            if(result == PICO_ERROR_GENERIC){
                cout << "\nError\n";
            }
            sleep_us(37);
            return result;
        }

        int InitLCD4BitMode1LineDisp(i2c_inst_t *i2c, int lcd_address){
            array<uint8_t, 4> buffer = InstructionsToBuffer(Instructions::FunctionSet4BitDispLine1);
            cout << "\nInitLCD4BitMode1LineDisp\n";
            int result = i2c_write_blocking(i2c, lcd_address, buffer.data(), buffer.size(), false);
            cout << "\n Write Status: " << result << "\n";
            if(result == PICO_ERROR_GENERIC){
                cout << "\nError\n";
            }
            sleep_us(37);
            return result;
        }

        int TurnOnDisplay(i2c_inst_t *i2c, int lcd_address){
            array<uint8_t, 4> buffer = InstructionsToBuffer(Instructions::DisplayOnControl);
            cout << "\nTurnOnDisplay\n";
            int result = i2c_write_blocking(i2c, lcd_address, buffer.data(), buffer.size(), false);
            cout << "\n Write Status: " << result << "\n";
            if(result == PICO_ERROR_GENERIC){
                cout << "\nError\n";
            }
            sleep_us(37);
            return result;
        }

        int TurnOffDisplay(i2c_inst_t *i2c, int lcd_address){
            array<uint8_t, 4> buffer = InstructionsToBuffer(Instructions::DisplayOffControl);
            cout << "\nTurnOffDisplay\n";
            int result = i2c_write_blocking(i2c, lcd_address, buffer.data(), buffer.size(), false);
            cout << "\n Write Status: " << result << "\n";
            if(result == PICO_ERROR_GENERIC){
                cout << "\nError\n";
            }
            sleep_us(37);
            return result;
        }

        int EntryModeSet(i2c_inst_t *i2c, int lcd_address){
            array<uint8_t, 4> buffer = InstructionsToBuffer(Instructions::EntryModeSet);
            cout << "\nEntryModeSet\n";
            int result = i2c_write_blocking(i2c, lcd_address, buffer.data(), buffer.size(), false);
            cout << "\n Write Status: " << result << "\n";
            if(result == PICO_ERROR_GENERIC){
                cout << "\nError\n";
            }
            sleep_us(37);
            return result;
        }

        int SetCurrentLine1(i2c_inst_t *i2c, int lcd_address){
            array<uint8_t, 4> buffer = InstructionsToBuffer(Instructions::SetCurrentLine1);
            cout << "\nSetCurrentLine1\n";
            int result = i2c_write_blocking(i2c, lcd_address, buffer.data(), buffer.size(), false);
            cout << "\n Write Status: " << result << "\n";
            if(result == PICO_ERROR_GENERIC){
                cout << "\nError\n";
            }
            sleep_us(37);
            return result;
        }

        int ReturnHome(i2c_inst_t *i2c, int lcd_address){
            array<uint8_t, 4> buffer = InstructionsToBuffer(Instructions::ReturnHome);
            cout << "\nReturnHome\n";
            int result = i2c_write_blocking(i2c, lcd_address, buffer.data(), buffer.size(), false);
            cout << "\n Write Status: " << result << "\n";
            if(result == PICO_ERROR_GENERIC){
                cout << "\nError\n";
            }
            sleep_us(37);
            return result;
        }

        int CursorMoveRight(i2c_inst_t *i2c, int lcd_address){
            array<uint8_t, 4> buffer = InstructionsToBuffer(Instructions::CursorMoveRight);
            cout << "\nCursorMoveRight\n";
            int result = i2c_write_blocking(i2c, lcd_address, buffer.data(), buffer.size(), false);
            cout << "\n Write Status: " << result << "\n";
            if(result == PICO_ERROR_GENERIC){
                cout << "\nError\n";
            }
            sleep_us(37);
            return result;
        }

        int CursorMoveLeft(i2c_inst_t *i2c, int lcd_address){
            array<uint8_t, 4> buffer = InstructionsToBuffer(Instructions::CursorMoveLeft);
            cout << "\nCursorMoveLeft\n";
            int result = i2c_write_blocking(i2c, lcd_address, buffer.data(), buffer.size(), false);
            cout << "\n Write Status: " << result << "\n";
            if(result == PICO_ERROR_GENERIC){
                cout << "\nError\n";
            }
            sleep_us(37);
            return result;
        }

        int ClearDisplay(i2c_inst_t *i2c, int lcd_address){
            array<uint8_t, 4> buffer = InstructionsToBuffer(Instructions::ClearDisplay);
            cout << "\nClearDisplay\n";
            int result = i2c_write_blocking(i2c, lcd_address, buffer.data(), buffer.size(), false);
            cout << "\n Write Status: " << result << "\n";
            if(result == PICO_ERROR_GENERIC){
                cout << "\nError\n";
            }
            sleep_us(37);
            return result;
        }

        int WriteCharactersToLCD(i2c_inst_t *i2c, int lcd_address, uint8_t character){
            array<uint8_t, 4> buffer = {
                //Upper Part
                static_cast<uint8_t>((character & HLF8574T::MaskToGetUpperBits) | HLF8574T::Enable | HLF8574T::Backlight | HLF8574T::RegisterSelect),
                static_cast<uint8_t>((character & HLF8574T::MaskToGetUpperBits) | HLF8574T::Backlight | HLF8574T::RegisterSelect),
                //Lower Part
                static_cast<uint8_t>(((character & HLF8574T::MaskToGetLowerBits) << HLF8574T::ShiftLeftAmount) | HLF8574T::Enable | HLF8574T::Backlight | HLF8574T::RegisterSelect),
                static_cast<uint8_t>(((character & HLF8574T::MaskToGetLowerBits) << HLF8574T::ShiftLeftAmount) | HLF8574T::Backlight | HLF8574T::RegisterSelect)
            };
            int result = i2c_write_blocking(i2c, lcd_address, buffer.data(), buffer.size(), false);
            cout << "\n Write Status: " << result << "\n";
            if(result == PICO_ERROR_GENERIC){
                cout << "\nError at WriteCharactersToLCD\n";
            }
            sleep_us(37);
            return result;
        }
    }
}

#endif