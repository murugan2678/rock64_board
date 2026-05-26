/*  
    * Belimo EXT-KA-SQ100 Indoor Air Quality (IAQ) Sensor Reader
    * Modbus TCP/IP client for Pine64 (or any Linux ARM board)
    
    * Compile with:
            gcc -Wall -O2 belimo_iaq_reader.c -o belimo_iaq_reader -lmodbus

    * Run:
            ./belimo_iaq_reader
 
    * Requirements:
            *  sudo apt update
            *  sudo apt install libmodbus-dev
            


    * Datasheet Link  :   https://www.belimo.com/in/shop/en_GB/p?code=EXT-KA-SQ100
    
    * Datasheet
      Modbus Register :   https://www.belimo.com/mam/asia-pacific/pictures_and_graphics/product_range/EXT-KA/belimo_Modbus-Register_EXT-KA-SQ100.pdf

*/



#include "config.h"
#include <modbus/modbus.h>
#include <stdio.h>


int read_belimo_iaq_registers(uint16_t *regs)
{

    modbus_t *ctx = NULL;
    int modRd;  

   // uint16_t regs[64];
    //  modbus_t *modbus_new_tcp(const char *ip, int port);
    ctx = modbus_new_tcp(TCP_IP, PORT);
    if (ctx == NULL)
    {
        // perror("modbus tcp cannot open");
        fprintf(stderr, "modbus_new_tcp failed: %s\n", modbus_strerror(errno));
        return -1;
    }

    //  int modbus_set_slave(modbus_t *ctx, int slave);
    if (modbus_set_slave(ctx, SLAVE_ID) == -1)
    {
        fprintf(stderr, "modbus_set_slave failed: %s\n", modbus_strerror(errno));
        // perror("modbus not set slave id");
        modbus_free(ctx);  
        return -1;
    }

    //  int modbus_connect(modbus_t *ctx);
    if (modbus_connect(ctx) == -1)
    {
        fprintf(stderr, "Connection failed: %s\n", modbus_strerror(errno));
        // perror("modbus connect failed");
        modbus_free(ctx);
        return -1;
    }

    printf("Connected to Belimo IAQ sensor %s:%d (slave %d)\n\n", TCP_IP, PORT, SLAVE_ID);

    /* input register */
    // int modbus_read_input_registers(modbus_t *ctx, int addr, int nb, uint16_t *dest);
    modRd = modbus_read_input_registers(ctx,START_ADDRS, NUM_REGISTERS, regs);
    if (modRd == -1)
    {
        fprintf(stderr, "modbus_read_registers failed: %s (errno=%d)\n", 
                modbus_strerror(errno), errno);
        //perror("modbus read failed");
        modbus_close(ctx);
        modbus_free(ctx);
        return -1;
    }

    // cleanup
    modbus_close(ctx);
    modbus_free(ctx);

    return modRd;   // return number of registers actually read
}
