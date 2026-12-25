#pragma STRING (far)
/*
 * Copyright(c) Realtek Semiconductor Corporation, 2009
 * All rights reserved.
 *
 * $Revision$
 * $Date$
 *
 * Purpose : The handler of HTTP request to user function
 *
 * Feature : Response the request related to user function
 *
 */

/*
 * Include Files
 */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <salflash.h>
#include <salsys.h>

#include <web/web_api.h>
#include "web_user.h"
#include <syslog/syslogdefs.h>

uint8 Get_Response[96];    /* FIX: was [75]. Longest status line = 90 incl. NUL. XDATA is almost full (L107): do not enlarge. Copy is bounded. */
/*
 * Symbol Definition
 */


/*
 * Data Declaration
 */

/*
 * Function Declaration
 */
void send_str_web(uint8* tempData);
void Fetching_Set_Response(char* tempData);
extern void rtc_cache_invalidate(void);   /* web_ip.c: forget the stored GET_RTC line */
/*
 * Function: get_user
 * ------------------
 * Displays user account management page for username/password changes.
 * Shows current username and password fields with confirmation.
 * Uses JavaScript to validate password match before submission.
 * Modern clean UI with form styling and validation.
 */
int32 get_user(struct http_request_s *pReq)
{
    uint8 username[SAL_FLSH_USR_USERNAME_LEN + 1];
    uint8 password[SAL_FLSH_USR_PASSWORD_LEN + 1];

    sal_flash_sysAccount_get(username, password);

    WEB_BEGIN(pReq);

    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: text/html");

    WEB_PRINTF(pReq, "<html>\n");
    WEB_PRINTF(pReq, "<head>\n");
    WEB_PRINTF(pReq, "<title>User Account Setting</title>\n");
    
    // Minimal CSS
    WEB_PRINTF(pReq, "<style>\n");
    WEB_PRINTF(pReq, "body{font-family:Arial,sans-serif;background:#f4f7fa;margin:0;padding:20px;}\n");
    WEB_PRINTF(pReq, "h1{text-align:center;color:#333;margin-bottom:20px;}\n");
    WEB_PRINTF(pReq, ".card{background:white;border-radius:8px;box-shadow:0 2px 4px rgba(0,0,0,.1);padding:20px;max-width:500px;margin:0 auto;}\n");
    WEB_PRINTF(pReq, ".form-group{margin-bottom:15px;}\n");
    WEB_PRINTF(pReq, "label{display:block;margin-bottom:5px;font-weight:bold;color:#555;}\n");
    WEB_PRINTF(pReq, "input[type=text],input[type=password]{width:100%%;padding:8px;border:1px solid #ddd;border-radius:4px;box-sizing:border-box;}\n");
    WEB_PRINTF(pReq, ".btn{background:#1e88e5;color:white;border:none;padding:10px 15px;border-radius:4px;cursor:pointer;font-size:14px;}\n");
    WEB_PRINTF(pReq, ".btn:hover{background:#1565c0;}\n");
    WEB_PRINTF(pReq, "</style>\n");
    
    // Simplified JavaScript validation
    WEB_PRINTF(pReq, "<script>\n");
    WEB_PRINTF(pReq, "function ConfirmAccount(){\n");
    WEB_PRINTF(pReq, "var form=document.accountform;\n");
    WEB_PRINTF(pReq, "if(form.mpass.value!=form.mpass2.value){alert(\"Passwords do not match.\");return false;}\n");
    WEB_PRINTF(pReq, "return true;\n");
    WEB_PRINTF(pReq, "}\n");
    WEB_PRINTF(pReq, "</script>\n");
    WEB_PRINTF(pReq, "</head>\n");
    
    // Modern body
    WEB_PRINTF(pReq, "<body>\n");
    WEB_PRINTF(pReq, "<h1>User Account Setting</h1>\n");
    WEB_PRINTF(pReq, "<div class=\"card\">\n");
    WEB_PRINTF(pReq, "<form method=\"post\" name=\"accountform\" action=\"user.cgi\" onSubmit=\"return ConfirmAccount()\">\n");
    
    // Username field
    WEB_PRINTF(pReq, "<div class=\"form-group\">\n");
    WEB_PRINTF(pReq, "<label for=\"username\">New Username</label>\n");
    WEB_PRINTF(pReq, "<input type=\"text\" id=\"username\" name=\"mname\" maxlength=\"16\" value=\"%s\">\n", username);
    WEB_PRINTF(pReq, "</div>\n");
    
    // Password field
    WEB_PRINTF(pReq, "<div class=\"form-group\">\n");
    WEB_PRINTF(pReq, "<label for=\"password\">New Password</label>\n");
    WEB_PRINTF(pReq, "<input type=\"password\" id=\"password\" name=\"mpass\" maxlength=\"%d\">\n", (uint16)SAL_FLSH_USR_PASSWORD_LEN);
    WEB_PRINTF(pReq, "</div>\n");
    
    // Confirm Password field
    WEB_PRINTF(pReq, "<div class=\"form-group\">\n");
    WEB_PRINTF(pReq, "<label for=\"confirmPassword\">Confirm Password</label>\n");
    WEB_PRINTF(pReq, "<input type=\"password\" id=\"confirmPassword\" name=\"mpass2\" maxlength=\"%d\">\n", (uint16)SAL_FLSH_USR_PASSWORD_LEN);
    WEB_PRINTF(pReq, "</div>\n");
    
    // Submit button
    WEB_PRINTF(pReq, "<div style=\"text-align:center;margin-top:20px;\">\n");
    WEB_PRINTF(pReq, "<input type=\"submit\" class=\"btn\" value=\"Apply Changes\">\n");
    WEB_PRINTF(pReq, "<input type=\"hidden\" name=\"cmd\" value=\"passwd\">\n");
    WEB_PRINTF(pReq, "</div>\n");
    
    WEB_PRINTF(pReq, "</form>\n");
    WEB_PRINTF(pReq, "</div>\n");
    WEB_PRINTF(pReq, "</body>\n");
    WEB_PRINTF(pReq, "</html>\n");

    WEB_END(pReq);

    return SUCCESS;
}


/*
 * Function: post_user
 * -------------------
 * Processes user account form submission.
 * Extracts username and password from POST data.
 * Calls sal_flash_sysAccount_set() to save credentials.
 * Logs password change event to syslog.
 */
int32 post_user(struct http_request_s *pReq)
{
    uint8  *pValue;
    uint8  username[SAL_FLSH_USR_USERNAME_LEN + 1];
    uint8  password[SAL_FLSH_USR_PASSWORD_LEN + 1];

    /* get variables */
    WEB_VAR(pReq, "mname", &pValue);
    if (pValue) {
        //memcpy(username, pValue, SAL_FLSH_USR_USERNAME_LEN);
        strcpy(username, pValue);
    }
    
    WEB_VAR(pReq, "mpass", &pValue);
    if (pValue) {
        //memcpy(password, pValue, SAL_FLSH_USR_PASSWORD_LEN);
        strcpy(password, pValue);
    }

    /* Save user account */
    sal_flash_sysAccount_set(username, password);

	syslog_add_new_buf_entry(SYSLOG_MSG_PASSWORD_CHANGED, 0);
		
    get_user(pReq);

    return SUCCESS;
}

uint8 start_pdu_status = 0;
extern uint8 start_rtc_data;
extern uint8 start_alarm_data;

/* Seconds to keep GET_STATUS off the UART after a threshold or outlet command.
   The 1-second SNMP tick is the only place GET_STATUS is printed. */
uint8 uart_tx_hold = 0;

void uart_cmd_arm(uint8 sec)
{
    start_pdu_status = 0;
    uart_tx_hold = sec ? sec : 1;
}

/* [BUSY] A status request must NOT switch GET_STATUS polling back on while a
   command is still on the UART (uart_tx_hold != 0). uart_cmd_arm() clears
   start_pdu_status; before this change the next get_pdu_status request set it
   again at once and GET_STATUS was sent in the middle of P:/SAVE/THR_GET.
   The reply data (Get_Response) is returned in either case. */
int32 get_pdu_status(struct http_request_s *pReq)
{
		start_alarm_data = 0;
		start_rtc_data = 0;
    if (uart_tx_hold == 0) start_pdu_status = 1;
		//printf("GET_STATUS\r\n");
    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_PRINTF(pReq, "%s",Get_Response);
    WEB_END(pReq);
    return SUCCESS;
}

/*
 * Function: send_str_web
 * ----------------------
 * Stores string data for web response in global buffer.
 * Copies tempData to Get_Response for later use.
 * Called by UART processing to pass data to web interface.
 */
void send_str_web(uint8* tempData)
{
		/* FIX: bounded copy (was unbounded strcpy into a 75-byte buffer) */
		strncpy((char*)Get_Response, (char*)tempData, sizeof(Get_Response) - 1);
		Get_Response[sizeof(Get_Response) - 1] = '\0';
}

//void Fetching_Set_Response(char* tempData)
//{
//		strcpy(Set_Response, tempData);
//}



/* ==================================================================
 *  Per-outlet MIN / MAX threshold                         [THR-ZERO]
 *
 *  /set_threshold?port=N&min=X&max=Y   (X and Y are whole watts, 0..3000 W)
 *                                       forwarded unchanged to MCU1.
 *      -> UART0 -> MCU2 -> MCU1 :   P:N MIN:X MAX:Y
 *  /save_threshold                  -> SAVE
 *  /get_threshold_result?get=n      -> resets the cache to the zeros line
 *                                      {"T":n,"MIN":0,"MAX":0,"U":0,"V":0,"R":0,"E":0}
 *                                      and sends THR_GET:n to MCU2
 *  /get_threshold_result            -> the cache, or {} when empty
 *
 *  The UART parser (process_thr_line) fills the zeros line with whatever
 *  arrived and sets R:1. E = damage bits:
 *    1 T, 2 MIN, 4 MAX, 8 U, 16 V, 32 no closing brace.
 *  A damaged field stays 0.
 *
 *  Commands go out with printf() like SET_OUTLET / GET_RTC. send_str_web() is NOT
 *  a sender: it only stores the status reply, so it is not touched.
 * ================================================================== */
#define THR_MAX_VALUE   3000L           /* MCU1 power threshold maximum: 3000 W */

uint8 far Get_Response_THR[64];         /* cache; longest line is 55 chars + NUL (was 128: HDATA full, L107) */

uint8  thr_req_n = 0;                   /* outlet the page asked for; 0 = nothing asked */
uint8 thr_clean = 0;                    /* 1 = cache holds a reply with E == 0 */

/* Empty cache: the page sees "{}" */
void thr_cache_clear(void)
{
    Get_Response_THR[0] = '\0';
    thr_req_n = 0;
    thr_clean = 0;
}

/* One format string for both the zeros line and the filled line (saves CONST). */
static void thr_fmt(uint8 n, uint16 mn, uint16 mx, uint16 u, uint16 v, uint8 r, uint8 e)
{
    sprintf((char *)Get_Response_THR,
            "{\"T\":%d,\"MIN\":%d,\"MAX\":%d,\"U\":%d,\"V\":%d,\"R\":%d,\"E\":%d}",
            (int)n, (int)mn, (int)mx, (int)u, (int)v, (int)r, (int)e);
}

/* Default line for outlet n: nothing has arrived yet, everything is zero, R:0 */
static void thr_set_default(uint8 n)
{
    thr_fmt(n, 0, 0, 0, 0, 0, 0);
    thr_req_n = n;
    thr_clean = 0;
}

/* Called by the UART parser with the fields it could read (bad fields = 0).
   R = 1: a reply arrived.  E = damage bits. */
void Copy_THR_Fields(uint8 n, uint16 mn, uint16 mx, uint16 u, uint16 v, uint8 e)
{
    thr_fmt(n, mn, mx, u, v, 1, e);
    thr_clean = (e == 0) ? 1 : 0;
}

/* Whole-line replies ({"THR":[[..]]} and {"THRESHOLD_REPLY":".."}):
   stored as they are, trailing CR/LF removed. */
void Copy_THR_DATA(uint8 *tempData)
{
    uint8 n;

    strncpy((char *)Get_Response_THR, (char *)tempData, sizeof(Get_Response_THR) - 1);
    Get_Response_THR[sizeof(Get_Response_THR) - 1] = '\0';
    n = (uint8)strlen((char *)Get_Response_THR);
    while (n > 0 && (Get_Response_THR[n - 1] == '\r' || Get_Response_THR[n - 1] == '\n'))
    {
        Get_Response_THR[--n] = '\0';
    }
    thr_clean = 0;
}

/* "key=<digits>" inside the query string (text after '?'). Exact key match,
   digits only (no sign), stops at space / CR / LF. 0 = found, -1 = missing/malformed */
static int thr_query_int(const char *qs, const char *key, long *out)
{
    size_t klen;
    long   val;
    uint8  digits;

    klen = strlen(key);
    while (*qs && *qs != ' ' && *qs != '\r' && *qs != '\n')
    {
        if (strncmp(qs, key, klen) == 0 && qs[klen] == '=')
        {
            qs += klen + 1;
            val = 0;
            digits = 0;
            while (*qs >= '0' && *qs <= '9' && digits < 6)
            {
                val = val * 10 + (*qs - '0');
                qs++;
                digits++;
            }
            if (digits == 0) return -1;
            if (*qs != '&' && *qs != ' ' && *qs != '\r' && *qs != '\n' && *qs != '\0') return -1;
            *out = val;
            return 0;
        }
        while (*qs && *qs != '&' && *qs != ' ' && *qs != '\r' && *qs != '\n') qs++;
        if (*qs == '&') qs++;
    }
    return -1;
}

int32 set_threshold_handler(struct http_request_s *pReq)
{
    long        port = -1, tmin = -1, tmax = -1;
    const char *path;
    const char *qs;
    uint8       ok = 0;

    path = pReq->pPath ? (const char *)pReq->pPath : (const char *)pReq->path;
    qs = path ? strchr(path, '?') : 0;

    if (qs)
    {
        qs++;
        if (thr_query_int(qs, "port", &port) == 0 &&
            thr_query_int(qs, "min",  &tmin) == 0 &&
            thr_query_int(qs, "max",  &tmax) == 0 &&
            port >= 1 && port <= 8 &&
            tmin >= 0 && tmax <= THR_MAX_VALUE && tmin < tmax)
        {
            ok = 1;
        }
    }

    WEB_BEGIN(pReq);

    if (ok)
    {
        WEB_STATUS(pReq, HTTP_STATUS_OK);
    }
    else
    {
        WEB_STATUS(pReq, HTTP_STATUS_BAD_REQUEST);
    }

    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");

    if (ok)
    {
        thr_cache_clear();

        uart_cmd_arm(2);
        printf("P:%d MIN:%d MAX:%d\r\n",
               (int)port, (int)tmin, (int)tmax);

        WEB_PRINTF(pReq,
            "{\"status\":\"sent\",\"port\":%d,\"min\":%d,\"max\":%d}",
            (int)port, (int)tmin, (int)tmax);
    }
    else
    {
        WEB_PUTS(pReq,
            "{\"error\":\"need port=1..8, 0<=min<max<=3000 W\"}");
    }

    WEB_END(pReq);

    return ok ? SUCCESS : FAILED;
}

/* /save_threshold : tell MCU1 to store the thresholds that were configured */
int32 save_threshold_handler(struct http_request_s *pReq)
{
    thr_cache_clear();
    uart_cmd_arm(2);
    printf("SAVE\r\n");

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");
    WEB_PUTS(pReq, "{\"status\":\"sent\"}");
    WEB_END(pReq);
    return SUCCESS;
}

/* ------------------------------------------------------------------
 *  /clear_alarm?out=1..8&act=1|0
 *  Cancels ONE daily schedule: outlet <out>, action <act>
 *  (act 1 = the ON schedule, act 0 = the OFF schedule).
 *  MCU2 command: CLEARALARM:<out><act>   e.g. CLEARALARM:31
 *  MCU2 disables only that schedule, clears its "already fired" record and
 *  any queued action, and stores the change in EEPROM. The stored time stays;
 *  only the enabled state becomes 0 (value 0 in the "ON"/"OFF" arrays of the
 *  GET_RTC line). The stored GET_RTC line is dropped so the page cannot show
 *  the old schedule again.
 *  Must stay in this file: it uses the static function thr_query_int().
 * ------------------------------------------------------------------ */
int32 clear_alarm_handler(struct http_request_s *pReq)
{
    long        o = -1, a = -1;
    const char *path;
    const char *qs;
    uint8       ok = 0;

    path = pReq->pPath ? (const char *)pReq->pPath : (const char *)pReq->path;
    qs   = path ? strchr(path, '?') : 0;

    if (qs &&
        thr_query_int(qs + 1, "out", &o) == 0 &&
        thr_query_int(qs + 1, "act", &a) == 0 &&
        o >= 1 && o <= 8 && a >= 0 && a <= 1)
        ok = 1;

    WEB_BEGIN(pReq);
    if (ok)
    {
        WEB_STATUS(pReq, HTTP_STATUS_OK);
    }
    else
    {
        WEB_STATUS(pReq, HTTP_STATUS_BAD_REQUEST);
    }
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");

    if (ok)
    {
        uart_cmd_arm(2);                      /* keep GET_STATUS off the UART */
        rtc_cache_invalidate();               /* old schedule data must not be shown */
        printf("CLEARALARM:%d%d\r\n", (int)o, (int)a);
        WEB_PRINTF(pReq, "{\"status\":\"sent\",\"out\":%d,\"act\":%d}", (int)o, (int)a);
    }
    else
    {
        WEB_PUTS(pReq, "{\"error\":\"need out=1..8 and act=0|1\"}");
    }

    WEB_END(pReq);
    return ok ? SUCCESS : FAILED;
}

/* ------------------------------------------------------------------
 *  NEW: /uart_hold?sec=0..30        [EDITLOCK]
 *  Keeps the UART free while the user edits a threshold on the PDU page.
 *    sec = 1..30 : stop GET_STATUS and GET_RTC polling at once and keep
 *                  get_pdu_status from switching it on again for sec seconds
 *                  (same mechanism as uart_cmd_arm; the 1-second tick counts
 *                  uart_tx_hold down, so the hold ends by itself if the browser
 *                  closes or the page stops asking).
 *    sec = 0     : release at once. The next get_pdu_status request switches
 *                  GET_STATUS polling back on, so the page starts fresh.
 *  Nothing is sent on the UART. Must stay in this file: it uses the static
 *  function thr_query_int().
 * ------------------------------------------------------------------ */
int32 uart_hold_handler(struct http_request_s *pReq)
{
    long        n = -1;
    const char *path;
    const char *qs;
    uint8       ok = 0;

    path = pReq->pPath ? (const char *)pReq->pPath : (const char *)pReq->path;
    qs   = path ? strchr(path, '?') : 0;

    if (qs && thr_query_int(qs + 1, "sec", &n) == 0 && n >= 0 && n <= 30)
        ok = 1;

    if (ok)
    {
        if (n > 0)
        {
            uart_cmd_arm((uint8)n);       /* start_pdu_status = 0, uart_tx_hold = n */
            start_rtc_data   = 0;         /* no GET_RTC either */
            start_alarm_data = 0;
        }
        else
        {
            uart_tx_hold = 0;             /* release: get_pdu_status may switch polling on again */
        }
    }

    WEB_BEGIN(pReq);
    if (ok)
    {
        WEB_STATUS(pReq, HTTP_STATUS_OK);
    }
    else
    {
        WEB_STATUS(pReq, HTTP_STATUS_BAD_REQUEST);
    }
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");

    if (ok)
    {
        WEB_PRINTF(pReq, "{\"status\":\"ok\",\"hold\":%d}", (int)n);
    }
    else
    {
        WEB_PUTS(pReq, "{\"error\":\"need sec=0..30\"}");
    }

    WEB_END(pReq);
    return ok ? SUCCESS : FAILED;
}

/* Check whether this request explicitly asks for a fresh MCU threshold read.
   The SDK may expose the query either as part of pPath/path or as parsed vars. */
static uint8 thr_is_read_request(struct http_request_s *pReq)
{
    const char *path;
    int i;

    path = pReq->pPath ? (const char *)pReq->pPath : (const char *)pReq->path;

    if (path && strstr(path, "request=1") != 0)
        return 1;

    /* Fallback: use the HTTP server's parsed query variables. */
    if (pReq->pVar_Temp)
    {
        char *var_buffer = (char *)pReq->pVar_Temp;

        for (i = 0; i < pReq->Var_Count; i++)
        {
            char *name = var_buffer + pReq->Var[i].name_offset;
            char *value = var_buffer + pReq->Var[i].value_offset;

            if (strcmp(name, "request") == 0 && strcmp(value, "1") == 0)
                return 1;
        }
    }

    return 0;
}

/* /get_threshold_result?get=n     : reset the cache to the zeros line for outlet n,
                                     then ask MCU2 (THR_GET:n)
   /get_threshold_result?request=1 : legacy full read (THR_READ)
   /get_threshold_result           : returns the cache ({} if empty) */
int32 get_threshold_result(struct http_request_s *pReq)
{
    uint8       request_read;
    long        gn = 0;
    const char *path;
    const char *qs;

    path = pReq->pPath ? (const char *)pReq->pPath : (const char *)pReq->path;
    qs   = path ? strchr(path, '?') : 0;

    if (qs && thr_query_int(qs + 1, "get", &gn) == 0 && gn >= 1 && gn <= 8)
    {
        thr_set_default((uint8)gn);              /* zeros, R:0 until MCU2 answers */
        uart_cmd_arm(2);
        printf("THR_GET:%d\r\n", (int)gn);
    }
    else
    {
        request_read = thr_is_read_request(pReq);
        if (request_read)
        {
            thr_cache_clear();
            uart_cmd_arm(2);
            printf("THR_READ\r\n");
        }
    }

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");

    if (Get_Response_THR[0])
        WEB_PRINTF(pReq, "%s", (char *)Get_Response_THR);
    else
        WEB_PUTS(pReq, "{}");

    WEB_END(pReq);
    return SUCCESS;
}

/* UART line statistics (diagnostics): http://<ip>/get_uart_stats
   ok = valid status lines, bad = broken lines dropped, zero = valid all-zero lines (sent by MCU2),
   ovr = RX ring overflows */
extern uint16 uart_stat_ok, uart_stat_bad, uart_stat_zero;
/* Increment this variable in the UART RX-ring overflow handler if available. */
uint16 uart_stat_ovr = 0;
int32 get_uart_stats(struct http_request_s *pReq)
{
    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");
    WEB_PRINTF(pReq, "{\"ok\":%u,\"bad\":%u,\"zero\":%u,\"ovr\":%u}",
               (unsigned int)uart_stat_ok, (unsigned int)uart_stat_bad,
               (unsigned int)uart_stat_zero, (unsigned int)uart_stat_ovr);
    WEB_END(pReq);
    return SUCCESS;
}

/*
 * Function: set_port_handler
 * --------------------------
 * Single handler for all ports (1-8) - extracts port number from URL path
 */

int32 set_port_handler(struct http_request_s *pReq)
{
    int state = -1, counts = 0,i=0;
    int port_num = -1;
    char *path = NULL;
    char state_str[8] = {0};
    char *qmark = NULL;
    int retry_count = 0;
    int max_retries = 50; // 50 * 10ms = 500ms timeout
    
    // Get the path - try pPath first, then path array
    if (pReq->pPath) {
        path = (char*)pReq->pPath;
    } else if (pReq->path) {
        path = (char*)pReq->path;
    }
    
    if (!path) {
        WEB_BEGIN(pReq);
        WEB_STATUS(pReq, HTTP_STATUS_BAD_REQUEST);
        WEB_HEADER(pReq, "Content-Type: text/plain");
        WEB_PRINTF(pReq, "Error: No path");
        WEB_END(pReq);
        return FAILED;
    }
    
    // Extract port number from path: /set_portX -> X
    if (strncmp(path, "/set_port", 9) == 0) {
        port_num = atoi(path + 9);
    }
    
    // Method 1: Try parsing from query string in path
    qmark = strchr(path, '?');
    if (qmark) {
        char *state_ptr = strstr(qmark, "state=");
        if (state_ptr) {
            state = atoi(state_ptr + 6);
        }
    }
    
    // Method 2: Try pVar_Temp (if the server parsed it already)
    if (state == -1 && pReq->pVar_Temp) {
        char *var_buffer = (char*)pReq->pVar_Temp;
        
        for (i = 0; i < pReq->Var_Count; i++) {
            char *name = var_buffer + pReq->Var[i].name_offset;
            char *value = var_buffer + pReq->Var[i].value_offset;
            int value_len = pReq->Var[i].value_length;
            
            if (strcmp(name, "state") == 0) {
                int len = (value_len < 7) ? value_len : 7;
                strncpy(state_str, value, len);
                state_str[len] = '\0';
                state = atoi(state_str);
                break;
            }
        }
    }
    
    // Method 3: Try pBody (for POST requests)
    if (state == -1 && pReq->pBody) {
        char *state_ptr = strstr((char*)pReq->pBody, "state=");
        if (state_ptr) {
            state = atoi(state_ptr + 6);
        }
    }
    
    // Validate state
    if (state != 0 && state != 1) {
        WEB_BEGIN(pReq);
        WEB_STATUS(pReq, HTTP_STATUS_BAD_REQUEST);
        WEB_HEADER(pReq, "Content-Type: application/json");
        WEB_PRINTF(pReq, "{\"error\":\"Invalid state (must be 0 or 1)\",\"received\":%d}", state);
        WEB_END(pReq);
        return FAILED;
    }
    
    // Validate port number
    if (port_num < 1 || port_num > 8) {
        WEB_BEGIN(pReq);
        WEB_STATUS(pReq, HTTP_STATUS_BAD_REQUEST);
        WEB_HEADER(pReq, "Content-Type: application/json");
        WEB_PRINTF(pReq, "{\"error\":\"Invalid port number (must be 1-8)\",\"received\":%d}", port_num);
        WEB_END(pReq);
        return FAILED;
    }
    
    /* Outlet on/off. Hold GET_STATUS so it cannot split this line. */
    uart_cmd_arm(2);
    printf("SET_OUTLET:%d STATE:%d\r\n", port_num, state);


		WEB_BEGIN(pReq);
		WEB_STATUS(pReq, HTTP_STATUS_OK);
		WEB_HEADER(pReq, "Content-Type: application/json");
		WEB_PRINTF(pReq, "{\"port\":%d,\"state\":%d,\"status\":\"ok\"}\r\n",port_num,state);
		//WEB_PRINTF(pReq, "%s",Set_Response);
		WEB_END(pReq);

    
    return SUCCESS;
}