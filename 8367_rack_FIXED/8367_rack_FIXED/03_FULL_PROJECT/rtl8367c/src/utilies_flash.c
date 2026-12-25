#pragma STRING (far)
#include <local/config.h>
#include <reg_sfr.h>
#include <stdio.h>
#include <string.h>

#include <salutil.h>
#include <salsys.h>
#include <salflash.h>

#include "common.h"
#include "asicreg.h"
#include "web_user.h"
#include <web/web_api.h>


/* Extern Functions Declaration */
extern void send_str_web(uint8* tempData);
extern void Copy_RTC_DATA(uint8* tempData);
extern void Copy_THR_DATA(uint8* tempData);   /* web_user.c: whole-line threshold reply (legacy) */
extern void Copy_Alarm_DATA(uint8* tempData);

/* [THR-ZERO] web_user.c: per-outlet threshold cache with default zeros */
extern uint8  thr_req_n;                       /* outlet the page asked for (0 = none) */
extern void   Copy_THR_Fields(uint8 n, uint16 mn, uint16 mx, uint16 u, uint16 v, uint8 e);
extern uint8  thr_clean;                       /* 1 = cache already holds a reply with E == 0 */
extern uint8  uart_tx_hold;                    /* drop the GET_STATUS hold once a reply is in */

extern void update_json_string(const char *new_json);
extern void Fetching_Set_Response(char* tempData);
/* Function Declaration */
void process_uart_string(void);

uint8  far m_u8_uart_str[190];            /* sys_uart_cmd() drops lines of 180+ chars (was 234: HDATA full, L107) */
uint8 m_u8_temp_cntr = 0;

/* 1 while the line being received started with '{'.
   The CLI switch() must never run on bytes of a JSON line. */
static uint8 m_u8_in_json = 0;

extern uint16 uart_stat_ovr;              /* defined in web_user.c */

/* TEMPORARY polled receive (replace by the isr.c RX ring later):
   returns the received byte, or 0xFF if none. Reads RI only and never
   touches TI, so printf/putchar are not affected. */
uint8 uart_rx_get(void)
{
    uint8 c;

    if(RI)
    {
        c = SBUF0;
        RI = 0;
        return c;
    }
    return 0xFF;
}
/* line statistics, readable at /get_uart_stats */
uint16 uart_stat_ok   = 0;                /* valid status lines accepted */
uint16 uart_stat_bad  = 0;                /* broken / incomplete lines dropped */
uint16 uart_stat_zero = 0;                /* valid lines that carry all-zero data (sent by MCU2) */


/* (dead commented-out vic_rand / print_buf block and the #if 0 hex2dec /
   getAddress blocks removed from this revision - they were not compiled) */

// Print Menu: Displays the main CLI menu with available commands and project name
void print_menu(void) large{
	OSAL_PRINTF("\n     ****************    %s    ****************\n", PROJECT_NAME);
	OSAL_PRINTF("     %c: Clear Screen\n", CLI_COMMAND_CLEAR);
    OSAL_PRINTF("     %c: Print IP\n", CLI_COMMAND_DUMP_IP);
	OSAL_PRINTF("     %c: Help Menu\n", CLI_COMMAND_HELP);
	OSAL_PRINTF("     %c: Enter Loader Mode\n", CLI_COMMAND_UPDATE);
    OSAL_PRINTF("     %c: Set MAC Address\n", CLI_COMMAND_MAC_SET);
    OSAL_PRINTF("     %c: Reboot\n", CLI_COMMAND_REBOOT);    
	OSAL_PRINTF("     ************************************************\n\n");
}

// Clear Screen: ANSI escape codes, clear terminal and cursor to home
void clearScreen(void) large{
	putchar(0x1B);
	putchar('[');
	putchar('2');
	putchar('J');
	putchar(0x1B);
	putchar('[');
	putchar('1');
	putchar(';');
	putchar('1');
	putchar('H');
	putchar(0);
}

// Get MAC Address: input XX:XX:XX:XX:XX:XX, optionally save to flash with 'y'
void cliGetMacAddr(void) large{
    uint8      tmp;
    char      buffer[18];
    uint16    ptr;
    uint32    timeout;
    sal_mac_t mac;

    ptr = 0;
    timeout = 0xFFFFFFFFUL;

    while(1)
    {
        tmp = uart_rx_get();

        /* no input, decrease timeout counter */
        if(0xFF == tmp)
        {
            timeout--;
            if(0 == timeout)
            {
                printf("Input timeout\n");
            }
        }
        else
        {
            if(0x0D == tmp)
            {
                buffer[17] = 0;
                buffer[ptr] = 0;
                if(0 == str_to_mac(mac.octet, buffer))
                {
                    sal_sys_mac_set(&mac);
                    printf("\nMAC address is set, save to flash?[y/n]: ");

                    timeout = 0xFFFFFFFFUL;
                    while(1)
                    {
                        tmp = uart_rx_get();
                        if(0xFF == tmp)
                        {
                            timeout--;
                            if(0 == timeout)
                            {
                                printf("Input timeout, MAC address is not saved to flash\n");
                                break;
                            }
                        }
                        else
                        {
                            printf("%c \n", tmp);
                            if(tmp == 'y')
                            {
                                printf("MAC address is saved to Flash\n");
                                sal_flash_sysMac_set(&mac);                                
                            }
                            else
                            {
                                printf("MAC address is not saved to Flash\n");
                            }
                            break;
                        }
                    }
                }
                else
                {
                    printf("\nError input\n");
                }
                
                break;
            }
            else
            {
                printf("%c", tmp);
                buffer[ptr++] = tmp;
                timeout = 0xFFFFFFFF;
            }
        }
    }
}

// Command Select: reads a single character from UART without blocking (0xFF = none)
uint8 cmd_select(void) large
{
	uint8 xdata cmd;
	cmd = uart_rx_get();
	return cmd;
}

// Change Clock: adjusts system clock divider for SPI flash access
void change_clock(uint16 xdata value) large{
	volatile uint32 xdata i;
	
	for(i=0;i<0x100;i++);
	if(value < 0x04) //8051 Clock >100Mhz
	{
        setReg(DW8051_RDY, (DW8051_RDY_RATE(value)|(1<<8)) );
	}
	else
    {
	    setReg(DW8051_RDY, (DW8051_RDY_RATE(value)) );
    }
	for(i=0;i<65535;i++);
	uart_init();
	timer_init();
	for(i=0;i<0x100;i++);
}

// Set 8051 Ready: sets bit 0 of DW8051_RDY to enable SPI flash access
void set_8051RDY() large{
	volatile uint32 xdata tmp;
	tmp = getReg(DW8051_RDY);

	setReg(DW8051_RDY, tmp |0x1);
}



// System UART Command: drains the UART, builds lines, runs CLI commands
void sys_uart_cmd()
{
    uint8 cmd;
    uint8 n;
    
    for(n = 0; n < 64; n++)
    {
        cmd = cmd_select();
        if(cmd == 0xFF) break;

        /* resync: every JSON line starts with '{' */
        if(cmd == '{')
        {
            m_u8_temp_cntr = 0;
            m_u8_in_json = 1;            /* block CLI commands until end of line */
        }

        m_u8_uart_str[m_u8_temp_cntr++] = cmd;
        if(cmd == 0x0A)
        {
            m_u8_uart_str[m_u8_temp_cntr] = '\0';
            process_uart_string();
            m_u8_temp_cntr = 0;
            m_u8_in_json = 0;
        }
        else if(m_u8_temp_cntr >= 180)
        {
            m_u8_temp_cntr = 0;          /* overlong / garbage line: drop */
            m_u8_in_json = 0;
            uart_stat_bad++;
        }

        if(!m_u8_in_json)
        {
			switch(cmd)
			{
				case CLI_COMMAND_HELP:
					print_menu();
					break;
				case CLI_COMMAND_CLEAR:
					clearScreen();
					break;
				case CLI_COMMAND_DUMP_IP:
					printf("  IP:%d.%d.%d.%d\n", (uint16)this_ip[0], (uint16)this_ip[1], (uint16)this_ip[2], (uint16)this_ip[3]);
					printf("Mask:%d.%d.%d.%d\n", (uint16)netmask[0], (uint16)netmask[1], (uint16)netmask[2], (uint16)netmask[3]);
					printf("  GW:%d.%d.%d.%d\n", (uint16)default_gateway.addr[0], (uint16)default_gateway.addr[1], (uint16)default_gateway.addr[2], (uint16)default_gateway.addr[3]);
					printf(" MAC:%02bX.%02bX.%02bX.%02bX.%02bX.%02bX\n", this_mac[0], this_mac[1], this_mac[2], this_mac[3], this_mac[4], this_mac[5]);
					break;
				case CLI_COMMAND_MAC_SET:
					printf("Format: XX:XX:XX:XX:XX:XX, press Enter to submit.\n");
					printf("input: ");
					cliGetMacAddr();
					break;
				default:
					break;
			};
        }
    }
}


uint8 m_u8_strlen;


/* Strict check of the PIC status line (MCU2 SendRTLJson):
   {"V":230.8,"P":[0,1,0,1,0,1,0,1],"I":[0,150,0,0,0,0,0,0]}\r\n
   Anything incomplete or glued together is rejected. */
static uint8 status_line_ok(const uint8 *s)
{
    uint8 i, k, j;

    if(strncmp((char *)s, "{\"V\":", 5) != 0) return 0;
    i = 5;
    k = 0;
    while(s[i] >= '0' && s[i] <= '9') { i++; k++; }
    if(k == 0 || k > 3) return 0;
    if(s[i] == '.')
    {
        i++;
        if(s[i] < '0' || s[i] > '9') return 0;
        i++;
    }
    if(strncmp((char *)&s[i], ",\"P\":[", 6) != 0) return 0;
    i += 6;
    for(k = 0; k < 8; k++)
    {
        if(s[i] != '0' && s[i] != '1') return 0;
        i++;
        if(k < 7)
        {
            if(s[i] != ',') return 0;
            i++;
        }
    }
    if(s[i] != ']') return 0;
    i++;
    if(strncmp((char *)&s[i], ",\"I\":[", 6) != 0) return 0;
    i += 6;
    for(k = 0; k < 8; k++)
    {
        j = 0;
        while(s[i] >= '0' && s[i] <= '9') { i++; j++; }
        if(j == 0 || j > 5) return 0;
        if(k < 7)
        {
            if(s[i] != ',') return 0;
            i++;
        }
    }
    if(s[i] != ']' || s[i + 1] != '}') return 0;
    return 1;
}

/* RTC line (MCU2 SendRTLJson, per-outlet schedules):
   {"H":..,"M":..,"S":..,"D":..,"MO":..,"Y":..,"ON":[8 values],"OFF":[8 values]}\r\n
   about 141 characters. Must be complete: ends with '}' and holds both arrays. */
static uint8 rtc_line_ok(const uint8 *s)
{
    uint8 n;

    n = (uint8)strlen((char *)s);
    while(n > 0 && (s[n - 1] == '\r' || s[n - 1] == '\n')) n--;
    if(n < 20 || s[n - 1] != '}') return 0;
    if(strstr((char *)s, "\"ON\":[") == 0) return 0;
    if(strstr((char *)s, "\"OFF\":[") == 0) return 0;
    return 1;
}

/* any complete JSON line: ends with '}' (CR/LF ignored) */
static uint8 json_line_complete(const uint8 *s)
{
    uint8 n;

    n = (uint8)strlen((char *)s);
    while(n > 0 && (s[n - 1] == '\r' || s[n - 1] == '\n')) n--;
    return (n >= 5 && s[n - 1] == '}') ? 1 : 0;
}

/* Old whole-table reply  {"THR":[[a,b]x8],"U":n}  (answer to THR_READ).
   The page no longer sends THR_READ (it reads one outlet at a time), so the
   strict parser is compiled out to save code in the common area.
   Set THR_LEGACY_TABLE to 1 to bring it back. */
#define THR_LEGACY_TABLE 0
#if THR_LEGACY_TABLE
static uint8 thr_skip_num(const uint8 *s, uint8 i, uint8 maxd)
{
    uint8 n = 0;
    while(s[i] >= '0' && s[i] <= '9') { i++; n++; }
    return (n >= 1 && n <= maxd) ? i : 0;
}

static uint8 thr_line_ok(const uint8 *s)
{
    uint8 i, k;

    if(strncmp((const char *)s, "{\"THR\":[[", 9) != 0) return 0;
    i = 9;
    for(k = 0; k < 8; k++)
    {
        i = thr_skip_num(s, i, 4); if(!i) return 0;
        if(s[i] != ',') return 0;
        i++;
        i = thr_skip_num(s, i, 4); if(!i) return 0;
        if(k < 7)
        {
            if(strncmp((const char *)&s[i], "],[", 3) != 0) return 0;
            i += 3;
        }
        else
        {
            if(strncmp((const char *)&s[i], "]],\"U\":", 7) != 0) return 0;
            i += 7;
        }
    }
    i = thr_skip_num(s, i, 3); if(!i) return 0;
    return (s[i] == '}') ? 1 : 0;
}

#endif

/* ==================================================================
 * [THR-ZERO] per-outlet threshold reply, fill-in parser.
 *
 * MCU2 reply for THR_GET:n :  {"T":n,"MIN":x,"MAX":y,"U":u,"V":v}\r\n
 * The RTL keeps a default line of zeros (set in web_user.c when the page
 * asks), and this parser fills in only the fields it can read:
 *
 *   {"T":n,"MIN":x,"MAX":y,"U":u,"V":v,"R":1,"E":e}
 *
 * E bits:  1 = T bad/missing    2 = MIN bad/missing   4 = MAX bad/missing
 *          8 = U bad/missing   16 = V bad/missing    32 = no closing '}'
 * A field is "bad" if its key is missing/damaged, it has no digits, its
 * digits are not followed by ',' or '}' (lost comma / glued text), or the
 * value is out of range (T 1..8, MIN/MAX 0..3000, U/V 0..1).
 * A bad field stays 0.  A digit lost INSIDE a number (800 -> 80) cannot be
 * detected without a checksum from MCU2.
 * ================================================================== */
static uint8 thr_field(const uint8 *s, const char *key, uint16 maxv, uint16 *out)
{
    const char *p;
    uint16      v;                             /* 16-bit only: no 32-bit multiply library */
    uint8       d;

    p = strstr((const char *)s, key);
    if(p == 0) return 1;                       /* key missing / damaged */
    p += strlen(key);

    v = 0;
    d = 0;
    while(*p >= '0' && *p <= '9')
    {
        if(v > 6552) return 1;                 /* would overflow 16 bit: out of range anyway */
        v = v * 10 + (uint16)(*p - '0');
        p++;
        d++;
    }
    if(d == 0) return 1;                       /* no digits */
    if(*p != ',' && *p != '}' && *p != '\r' && *p != '\n' && *p != '\0')
        return 1;                              /* lost comma or glued text */
    if(v > maxv) return 1;
    *out = v;
    return 0;
}

static void process_thr_line(const uint8 *s)
{
    uint16 t = 0, mn = 0, mx = 0, u = 0, v = 0;
    uint8  e = 0, n, len;

    if(thr_field(s, "\"T\":",   8,    &t) || t < 1) { e |= 1;  t  = 0; }
    if(thr_field(s, "\"MIN\":", 3000, &mn))         { e |= 2;  mn = 0; }
    if(thr_field(s, "\"MAX\":", 3000, &mx))         { e |= 4;  mx = 0; }
    if(thr_field(s, "\"U\":",   1,    &u))          { e |= 8;  u  = 0; }
    if(thr_field(s, "\"V\":",   1,    &v))          { e |= 16; v  = 0; }

    len = (uint8)strlen((const char *)s);
    while(len > 0 && (s[len - 1] == '\r' || s[len - 1] == '\n')) len--;
    if(len == 0 || s[len - 1] != '}') e |= 32;

    /* T missing -> assume the outlet that was asked for.
       T present but for another outlet, or nothing was asked -> stale, drop. */
    n = (t == 0) ? thr_req_n : (uint8)t;
    if(thr_req_n == 0 || n != thr_req_n) return;

    /* already holding a clean reply for this outlet: keep it */
    if(thr_clean) return;

    Copy_THR_Fields(n, mn, mx, u, v, e);
    uart_tx_hold = 0;
}

void process_uart_string(void)
{

	uint8 temp_var;
	uint8 okline;
	
	m_u8_strlen = strlen(m_u8_uart_str);
	if(m_u8_uart_str[0] == '{' && m_u8_uart_str[2] == 'V')
	{
		if(status_line_ok(m_u8_uart_str))
		{
			send_str_web(m_u8_uart_str);
			update_json_string(m_u8_uart_str);
			uart_tx_hold = 0;
			uart_stat_ok++;
			if(strstr((char *)m_u8_uart_str, "{\"V\":0.0,") != 0) uart_stat_zero++;
		}
		else
		{
			uart_stat_bad++;      /* keep the previous good data */
		}
	}
	else if(m_u8_uart_str[0] == '{' && m_u8_uart_str[2] == 'H')
	{
		if(rtc_line_ok(m_u8_uart_str)) Copy_RTC_DATA(m_u8_uart_str);
		else                           uart_stat_bad++;
	}
	else if(m_u8_uart_str[0] == '{' && m_u8_uart_str[2] == 'T')
	{
		if(strncmp((char *)m_u8_uart_str, "{\"THR\":", 7) == 0)
		{
#if THR_LEGACY_TABLE
			okline = thr_line_ok(m_u8_uart_str);          /* strict: corrupt = dropped */
			if(okline) Copy_THR_DATA(m_u8_uart_str);
			else       uart_stat_bad++;
#endif
			/* else: old whole-table line, ignored */
		}
		else if(strncmp((char *)m_u8_uart_str, "{\"THRESHOLD_REPLY\"", 18) == 0)
		{
			/* reply to SET / SAVE: complete line or drop */
			okline = json_line_complete(m_u8_uart_str);
			if(okline) { Copy_THR_DATA(m_u8_uart_str); uart_tx_hold = 0; }
			else       uart_stat_bad++;
		}
		else
		{
			/* per-outlet reply {"T":n,"MIN":..}: fill what arrived */
			process_thr_line(m_u8_uart_str);
		}
	}
	
	for(temp_var = 0; temp_var < (uint8)sizeof(m_u8_uart_str) ; temp_var++)
	{
		m_u8_uart_str[temp_var] = '\0';
	}
}