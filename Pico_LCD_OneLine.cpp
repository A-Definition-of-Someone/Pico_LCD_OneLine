#include <stdio.h>
#include <iostream>
#include "LCD_Definition.hpp"
#include <limits>
#include <ios>

// I2C defines
// This example will use I2C0 on GPIO8 (SDA) and GPIO9 (SCL) running at 400KHz.
// Pins can be changed, see the GPIO function select table in the datasheet for information on GPIO assignments
#define I2C_PORT i2c0
#define I2C_SDA 0
#define I2C_SCL 13
#define HD44780_ADDRESS 0x27

using std::cout, std::cin, std::string, std::numeric_limits, std::streamsize;

int main()
{
    stdio_init_all();

    //I2C Initialisation. Using it at 400Khz.
    i2c_init(I2C_PORT, 100*1000);
    
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    while (!stdio_usb_connected())
    {
        sleep_ms(100);
    }

    //Init the LCD
    cout << "\nSubmit any key to start\n";
    cin.get();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    //Fresh State
    while (true)
    {
        //SO LCD can be restarted
        while (true)
        {
            int status = 0;
            status = LCD::I2C::InitLCD4BitMode(I2C_PORT, HD44780_ADDRESS);
            if(status == -1){
                break;
            }
            sleep_ms(5000);
            status = LCD::I2C::InitLCD4BitMode1LineDisp(I2C_PORT, HD44780_ADDRESS);
            if(status == -1){
                break;
            }
            sleep_ms(5000);
            status = LCD::I2C::TurnOnDisplay(I2C_PORT, HD44780_ADDRESS);
            if(status == -1){
                break;
            }
            sleep_ms(5000);
            status = LCD::I2C::EntryModeSet(I2C_PORT, HD44780_ADDRESS);
            if(status == -1){
                break;
            }
            sleep_ms(5000);
            status = LCD::I2C::ClearDisplay(I2C_PORT, HD44780_ADDRESS);
            if(status == -1){
                break;
            }
            sleep_ms(5000);
            status = LCD::I2C::SetCurrentLine1(I2C_PORT, HD44780_ADDRESS);
            if(status == -1){
                break;
            }
            sleep_ms(5000);

            string characters = "";

            //SO user can keep entering characters until they decided to exit
            while (true)
            {
                cout << "\nEnter characters to be rendered on the LCD!\n" 
                     << "\nE to exit, R to restart, H to return home, > to move cursor to the right, < to move cursor to the left\n";
                cin >> characters;

                if(characters == "E" || characters == "e"){
                    break;
                }else if(characters == "R" || characters == "r"){
                    break;
                }else if(characters == "H" || characters == "h"){
                    LCD::I2C::ReturnHome(I2C_PORT, HD44780_ADDRESS);
                    continue;
                }else if(characters == ">"){
                    LCD::I2C::CursorMoveRight(I2C_PORT, HD44780_ADDRESS);
                    continue;
                }else if(characters == "<"){
                    LCD::I2C::CursorMoveLeft(I2C_PORT, HD44780_ADDRESS);
                    continue;
                }

                for (auto &&i : characters)
                {
                    LCD::I2C::WriteCharactersToLCD(I2C_PORT, HD44780_ADDRESS, i);
                }
            }

            if(characters == "E" || characters == "e"){
                break;
            }
            
        }
        
        cout << "Continue? (This is the chance to turn off Raspberry Pi Pico)\n";
        cout << "N to exit\n";
        string option = "N";
        cin >> option;
        if(option == "N" || option == "n"){
            break;
        }
        
    }

    //Deinit I2C pins
    i2c_deinit(I2C_PORT);

    //Exit I2C Mode
    gpio_set_function(I2C_SDA, GPIO_FUNC_NULL);
    gpio_set_function(I2C_SCL, GPIO_FUNC_NULL);

    gpio_disable_pulls(I2C_SDA);
    gpio_disable_pulls(I2C_SCL);
    
}
