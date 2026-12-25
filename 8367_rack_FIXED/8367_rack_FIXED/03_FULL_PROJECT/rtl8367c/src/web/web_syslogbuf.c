#pragma STRING (far)
/*
 * Copyright(c) Realtek Semiconductor Corporation, 2009
 * All rights reserved.
 *
 * $Revision$
 * $Date$
 *
 * Purpose : The handler of HTTP request to IP function
 *
 * Feature : Response the request related to IP function
 *
 */

/*
 * Include Files
 */
#include <string.h>
#include <stdio.h>

#include <salutil.h>
#include <salsys.h>
#include <salflash.h>
#include <flash_config.h>
#include <syslog/syslog.h>
#include <syslog/syslogdefs.h>
#include <sal/salsyslog.h>

#include <web/web_api.h>
#include "web_ip.h"
#include "web_util.h"   
#include <lib/lib_time.h>
#if 1
/*
 * Symbol Definition
 */
extern volatile uint32 data current_time;
/*
 * Data Declaration
 */

/*
 * Function Declaration
 */

/*
 * Function: int_to_str_syslog_severity
 * ------------------------------------
 * Converts syslog severity numeric value to display string.
 * Maps severity codes (Emergency, Alert, Error, etc.) to readable text.
 * Prints formatted table cell with severity name.
 * Used for syslog buffer display formatting.
 */
static void int_to_str_syslog_severity(uint8 severity, struct http_request_s *pReq)
{
	switch(severity)
	{
		case SYSLOG_SEV_EMERG:
			 WEB_PRINTF(pReq, "    <td width=\"15\">%s</td>\n", "Emergency");
			break;
		case SYSLOG_SEV_ALERT:
			WEB_PRINTF(pReq, "	  <td width=\"15\">%s</td>\n", "Alert");
			break;
		case SYSLOG_SEV_ERR:
			WEB_PRINTF(pReq, "	  <td width=\"15\">%s</td>\n", "Error");
			break;
		case SYSLOG_SEV_CRIT:
			WEB_PRINTF(pReq, "	  <td width=\"15\">%s</td>\n", "Critical");
			break;
		case SYSLOG_SEV_WARNING:
			WEB_PRINTF(pReq, "	  <td width=\"15\">%s</td>\n", "Warning");
			break;
		case SYSLOG_SEV_NOTICE:
			WEB_PRINTF(pReq, "	  <td width=\"15\">%s</td>\n", "Notice");
			break;
		case SYSLOG_SEV_INFO:
			WEB_PRINTF(pReq, "	  <td width=\"15\">%s</td>\n", "Info");
			break;
		case SYSLOG_SEV_DEBUG:
			WEB_PRINTF(pReq, "	  <td width=\"15\">%s</td>\n", "Debug");
			break;
		default:
			break;
	}
	return;
}

/*
 * Function: get_syslogbufsec
 * --------------------------
 * Displays syslog buffer contents in a formatted table.
 * Shows log ID, timestamp, severity, and message content.
 * Reads buffer entries from flash and converts timestamps.
 * Provides option to clear syslog messages.
 */
int32 get_syslogbufsec(struct http_request_s *pReq)
{
	sal_enable_t	syslogStatus = 0;
	uint16 headIndex = 0;
	uint16 tailIndex = 0;
	sal_flash_syslog_buf_entry_t sysLogBufEntry;
	uint16 logId = 1;
	struct tm ts;
	uint32 timestamp;
	char timeStr[30]={""};

//	syslog_head_idx_get(&headIndex);	
//	syslog_head_idx_get(&tailIndex);
	sal_syslog_buf_head_idx_get(&headIndex);
	sal_syslog_buf_tail_idx_get(&tailIndex);

    WEB_BEGIN(pReq);

    WEB_STATUS(pReq, HTTP_STATUS_OK);
	WEB_HEADER(pReq, "Content-Type: text/html");

	WEB_PRINTF(pReq, "<html>\n");
    WEB_PRINTF(pReq, "\n");
	WEB_PRINTF(pReq, "<head>\n");
	WEB_PRINTF(pReq, "<title>Syslog Buffer</title>\n");
	WEB_PRINTF(pReq, "<link rel=\"stylesheet\" type=\"text/css\" href=\"/style.css\">\n");
	WEB_PRINTF(pReq, "</head>\n");
	WEB_PRINTF(pReq, "\n");
	WEB_PRINTF(pReq, "<body>\n");
	WEB_PRINTF(pReq, "<center>\n");
	WEB_PRINTF(pReq, "\n");
	WEB_PRINTF(pReq, "<fieldset>\n");
	WEB_PRINTF(pReq, "<legend>System Logs</legend>\n");
    WEB_PRINTF(pReq, "<form method=\"post\" name=\"syslogbufsec\" action=\"/syslogbuf.cgi?page=syslogbufsec\">\n");

	if(headIndex == tailIndex)
	{
		WEB_PRINTF(pReq, "<legend>No Syslog message to show..</legend>\n");
	}
	else
	{
		WEB_PRINTF(pReq, "<table border=\"1\">\n");

		WEB_PRINTF(pReq, "	<tr>\n");
		WEB_PRINTF(pReq, "	  <th width=\"200\">Syslog Clear</th>\n");

		WEB_PRINTF(pReq, "		<td width=\"150\">\n");
		WEB_PRINTF(pReq, "		  <select name=\"state\" style=\"width:150\">\n");

		WEB_PRINTF(pReq, "		<option value=\"0\" selected >No \n");				  
		WEB_PRINTF(pReq, "		<option value=\"1\" >Yes \n");

		WEB_PRINTF(pReq, "		  </select>\n");
		WEB_PRINTF(pReq, "		</td>\n");

		WEB_PRINTF(pReq, "	<tr>\n");
		WEB_PRINTF(pReq, "</table>\n");

		WEB_PRINTF(pReq, "	<input type=\"submit\" value=\"   Apply   \">\n");
		WEB_PRINTF(pReq, "	<input type=\"hidden\" name=\"cmd\" value=\"syslogbuf\">\n");
		WEB_PRINTF(pReq, "	<br style=\"line-height:50%%\">\n");


		WEB_PRINTF(pReq, "<br>\n");
		WEB_PRINTF(pReq, "<table border=\"1\">\n");

	//	WEB_PRINTF(pReq, "	  <th width=\"15\">%d</th>\n", (uint16)headIndex);
	//	WEB_PRINTF(pReq, "	  <th width=\"15\">%d</th>\n", (uint16)tailIndex);
		WEB_PRINTF(pReq, "	  <th width=\"15\">ID</th>\n");
		WEB_PRINTF(pReq, "	  <th width=\"45\">Time</th>\n");
		WEB_PRINTF(pReq, "	  <th width=\"15\">Severity</th>\n");
		WEB_PRINTF(pReq, "	  <th width=\"450\">Message Content</th>\n");
	//headIndex = 0;
//	tailIndex = 1;


		while(headIndex != tailIndex)
		{
			memset(&sysLogBufEntry, 0x00, sizeof(sal_flash_syslog_buf_entry_t));
			sal_flash_syslog_buf_get(&sysLogBufEntry, headIndex);
			timestamp = sysLogBufEntry.timestamp;

			// Format time, "ddd yyyy-mm-dd hh:mm:ss zzz"
			calcDate(&ts, timestamp);
			sprintf(timeStr, "%s %d %02d:%02d:%02d	  \0", months[ts.tm_mon], (uint16)ts.tm_mday, (uint16)ts.tm_hour, (uint16)ts.tm_min, (uint16)ts.tm_sec);

			WEB_PRINTF(pReq, "  <tr>\n");
	//		WEB_PRINTF(pReq, "    <td width=\"15\">%d</td>\n", (uint16)sysLogBufEntry.sysLogIdBuf);
			WEB_PRINTF(pReq, "    <td width=\"15\">%d</td>\n", (uint16)logId);
			WEB_PRINTF(pReq, "    <td width=\"45\">%s</td>\n", timeStr);
			int_to_str_syslog_severity(sysLogBufEntry.sysLogSevBuf, pReq);

			if(sysLogBufEntry.sysLogIdBuf == SYSLOG_MSG_PORT_LINK_DOWN || sysLogBufEntry.sysLogIdBuf == SYSLOG_MSG_PORT_LINK_UP)
			{
				WEB_PRINTF(pReq, "    <td width=\"450\">Port %d %s</td>\n", (uint16)sysLogBufEntry.addInfo, syslogmsgcontent[sysLogBufEntry.sysLogIdBuf]);
			}
			else
			{
				WEB_PRINTF(pReq, "    <td width=\"450\">%s</td>\n", syslogmsgcontent[sysLogBufEntry.sysLogIdBuf]);
			}
			
	//		WEB_PRINTF(pReq, "    <td align=\"left\" style=\"width:250px;\">%s</td align=\"center\">\n", "HAPPY");
			WEB_PRINTF(pReq, "  </tr>\n");
			logId++;
			headIndex++;
			if(headIndex == SAL_SYS_LOG_BUF_MAX_ENTRY)
			{
				headIndex = 0; //wrap around
			}
		}
		WEB_PRINTF(pReq, "</table>\n");
	}

	WEB_PRINTF(pReq, "</form>\n");
	WEB_PRINTF(pReq, "</fieldset>\n");
	WEB_PRINTF(pReq, "</center>\n");
	WEB_PRINTF(pReq, "</body>\n");
	WEB_PRINTF(pReq, "</html>\n");

    WEB_END(pReq);

    return SUCCESS;

}

/*
 * Function: post_syslogbufsec
 * ---------------------------
 * Processes syslog buffer clear form submission.
 * Extracts clear state (Yes/No) from POST data.
 * If Yes, resets head/tail indices and clears buffer.
 * Saves configuration to flash and shows confirmation message.
 */
int32 post_syslogbufsec(struct http_request_s *pReq)
{
    uint8           *pValue;
	sal_enable_t	syslogBufClear = 0;

    WEB_VAR(pReq, "state", &pValue);
    if (pValue) {
        syslogBufClear = atoi(pValue);
    }
	
    if (syslogBufClear == 1)
    {
		sal_sys_syslog_headIdx_set(DFLT_SYSLOG_BUF_HEAD_IDX, 1);
		sal_sys_syslog_tailIdx_set(DFLT_SYSLOG_BUF_TAIL_IDX, 1);

		//Clear buffer
		sal_syslog_buf_head_idx_set(DFLT_SYSLOG_BUF_HEAD_IDX);	
		sal_syslog_buf_tail_idx_set(DFLT_SYSLOG_BUF_TAIL_IDX);
		
		sal_flash_cfg_save();

		printmsg(pReq, "Syslog Messages Cleared..");
    }
      
    get_syslogbufsec(pReq);

    return SUCCESS;
}
#endif


/* ==================================================================
 *  PDU port-name and threshold storage (flash) and helpers
 *
 *  Names      : sal_flash_pdu_names_get/set  (salflash.c, 8 x 33 bytes)
 *  Thresholds : sal_flash_pdu_thr_get/set    (salflash.c, own sector at
 *               FLSH_PDU_THR_START, whole watts 0..3000 per outlet)
 *
 *  get_pdu() reads both from flash and prints them straight into the
 *  page, so nothing has to be loaded from MCU1 when the page opens.
 *  (This section is above get_pdu() on purpose: get_pdu() uses it.)
 * ================================================================== */
#define PDU_NUM_PORTS      8
#define PDU_NAME_MAX_LEN   32
char far pdu_names[PDU_NUM_PORTS][PDU_NAME_MAX_LEN + 1] = {
    "", "", "", "", "", "", "", ""
};

/* Persistent outlet-name APIs implemented in salflash.c */
extern int32 sal_flash_pdu_names_get(uint8 far *pNames);
extern int32 sal_flash_pdu_names_set(uint8 far *pNames);

/* Persistent outlet-threshold APIs implemented in salflash.c
   (SAL_ERR_SUCCESS from _get only when a valid pair is stored) */
extern int32 sal_flash_pdu_thr_get(uint8 port, uint16 *pMin, uint16 *pMax);
extern int32 sal_flash_pdu_thr_set(uint8 port, uint16 mn, uint16 mx);

static int pdu_hex_value(char c)
{
    if(c >= '0' && c <= '9') return c - '0';
    if(c >= 'A' && c <= 'F') return c - 'A' + 10;
    if(c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

static void pdu_url_decode(const char *src, char *dst, int dst_size)
{
    int n = 0, hi, lo;
    if(!src || !dst || dst_size <= 0) return;
    while(*src && n < dst_size - 1)
    {
        if(*src == '%' && src[1] && src[2])
        {
            hi = pdu_hex_value(src[1]); lo = pdu_hex_value(src[2]);
            if(hi >= 0 && lo >= 0) { dst[n++] = (char)((hi << 4) | lo); src += 3; }
            else dst[n++] = *src++;
        }
        else if(*src == '+') { dst[n++] = ' '; src++; }
        else dst[n++] = *src++;
    }
    dst[n] = '\0';
}

static int pdu_get_query_str(struct http_request_s *pReq, const char *name,
                             char *out, int out_size)
{
    const char *p, *end, *ks, *ke;
    int nlen, i;
    if(!pReq || !pReq->pPath || !name || !out || out_size <= 0) return 0;
    nlen = (int)strlen(name); p = (const char *)pReq->pPath;
    while(*p && *p != '?' && *p != ' ' && *p != '\r' && *p != '\n') p++;
    if(*p != '?') return 0;
    p++; end = p;
    while(*end && *end != ' ' && *end != '\r' && *end != '\n') end++;
    while(p < end)
    {
        ks = p;
        while(p < end && *p != '=' && *p != '&') p++;
        ke = p;
        if(p < end && *p == '=')
        {
            p++;
            if((int)(ke - ks) == nlen && memcmp(ks, name, nlen) == 0)
            {
                i = 0;
                while(p < end && *p != '&' && i < out_size - 1) out[i++] = *p++;
                out[i] = '\0'; return 1;
            }
            while(p < end && *p != '&') p++;
        }
        if(p < end && *p == '&') p++;
    }
    return 0;
}

static void pdu_json_write_string(struct http_request_s *pReq, const char *s)
{
    char c;
    WEB_PUTS(pReq, "\"");
    while((c = *s++) != '\0')
    {
        if(c == '"' || c == '\\') { WEB_PUTS(pReq, "\\"); WEB_PRINTF(pReq, "%c", c); }
        else if((unsigned char)c >= 32) WEB_PRINTF(pReq, "%c", c);
    }
    WEB_PUTS(pReq, "\"");
}

/* name text inside an HTML attribute value="..." */
static void pdu_html_attr(struct http_request_s *pReq, const char *s)
{
    char  c;
    uint8 k = 0;
    while(k++ < PDU_NAME_MAX_LEN && (c = *s++) != '\0')
    {
        if(c == '"')      WEB_PUTS(pReq, "&quot;");
        else if(c == '&') WEB_PUTS(pReq, "&amp;");
        else if(c == '<') WEB_PUTS(pReq, "&lt;");
        else if(c == '>') WEB_PUTS(pReq, "&gt;");
        else if((unsigned char)c >= 32) WEB_PRINTF(pReq, "%c", c);
    }
}

/* Store MIN/MAX of one outlet in flash. 1 = stored (or already identical,
   then flash is not written again), 0 = rejected or flash error. */
static uint8 pdu_thr_store(int port, int mn, int mx)
{
    uint16 cm, cx;

    if(port < 1 || port > PDU_NUM_PORTS || mn < 0 || mx > 3000 || mn >= mx)
        return 0;

    if(sal_flash_pdu_thr_get((uint8)port, &cm, &cx) == SAL_ERR_SUCCESS &&
       cm == (uint16)mn && cx == (uint16)mx)
        return 1;

    return (sal_flash_pdu_thr_set((uint8)port, (uint16)mn, (uint16)mx) == SAL_ERR_SUCCESS) ? 1 : 0;
}


/*
 * Function: get_pdu
 * -----------------
 * PDU Rack 8 outlets control page.
 *   [GRID]  4 outlets per row (2 rows), 2 columns on narrow screens.
 *   [ALL]   "ALL ON" / "ALL OFF" buttons in the header.
 *   [UNIT]  MIN / MAX thresholds are whole watts (0-3000 W).
 *   [FLASH] Names and thresholds are read from flash HERE and printed
 *           into the page (value="..."), so the page shows them at once.
 *           An outlet whose threshold was never stored has empty Min/Max.
 *           "Sync from MCU1" (idle button, top right) reads all outlets
 *           from MCU1 one by one, then stores them in flash.
 *   [UI3]   Each outlet card has 3 blocks, one under the other:
 *             1. RELAY      : ON / OFF radios and Apply side by side
 *             2. NAME       : 32-character name box, small Edit + wide Save
 *             3. THRESHOLD  : Min / Max, small Edit + wide "Apply & Save"
 *           "Apply & Save" sends  P:n MIN:x MAX:y  (wait PENDING), then
 *           SAVE (wait SAVE OK), then (2 s later) stores the pair in flash.
 *   [PWR]   "Power: x W" per outlet = input voltage x outlet current.
 *   [NOCUR] The per-outlet "Current" line is hidden (commented out).
 *   [HOLD]  Auto refresh (every 5 s) pauses while the user is acting:
 *           - ON/OFF changed: 10 s to press Apply, otherwise the radio goes
 *             back to the real relay state, refresh resumes and
 *             "Change not applied" is shown.
 *           - Name / threshold Edit: 60 s idle, then the edit is cancelled
 *             and the old value is restored.
 *           - Apply, Save, All ON / All OFF and Sync also pause it.
 *   [BUSY]  UART-collision fix: while a threshold Apply / Sync is running,
 *           getPduData() returns at once (busy counter), so NO get_pdu_status
 *           request reaches the RTL and no GET_STATUS goes out on the UART in
 *           the middle of a threshold exchange. A status request that is
 *           already in flight is waited for first.
 *   [NOFLASHRACE] Flash writes (thrStore) happen only when the UART is quiet:
 *           Apply: 2 s after SAVE OK.  Sync: after ALL 8 outlets were read.
 *   [NORESEND] No automatic second SET after TIMEOUT: the result is shown and
 *           the user presses Apply again (a blind resend confused MCU1).
 *   [SCHED] Per-outlet schedule on every outlet card. About 5 s after load,
 *           then every 60 s, /get_rtc_time is read ("ON":[8] / "OFF":[8],
 *           value 0 = not set, else 1 + HH*60 + MM) and each outlet card
 *           shows  ON hh:mm  in dark green and  OFF hh:mm  in dark red.
 */
int32 get_pdu(struct http_request_s *pReq)
{
    int port = 0;

    /* names from flash (the thresholds are read per outlet in the loop) */
    if (sal_flash_pdu_names_get((uint8 far *)pdu_names) != SAL_ERR_SUCCESS)
        memset(pdu_names, 0, sizeof(pdu_names));

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: text/html");
    WEB_PUTS(pReq, "<html lang=\"en\"><head><meta charset=\"UTF-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1.0\"><title>PDU Rack 8 Outlets Control</title><style>\n");
    WEB_PUTS(pReq, "*{box-sizing:border-box;margin:0;padding:0}"
        ":root{--bg1:#eef0f2;--panel:#fff;--border:#dde1e6;--green:#2f9e44;--red:#e03131;--txt:#1c1f23;--txtdim:#6b7280}"
        "body{font-family:'Segoe UI',Arial,sans-serif;background:var(--bg1);min-height:100vh;padding:14px;color:var(--txt)}"
        ".container{max-width:1500px;margin:0 auto}"
        ".header{border-bottom:2px solid var(--green);padding:4px 4px 12px;margin-bottom:20px;display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:10px}"
        ".page-title{font-size:18px;font-weight:700;letter-spacing:.5px;text-transform:uppercase;color:var(--txt);display:flex;align-items:center;gap:8px}"
        ".page-title .ico{font-size:18px}"
        ".header-right{display:flex;align-items:center;gap:28px}"
        ".header-item{display:flex;flex-direction:column;align-items:flex-end;gap:2px;min-width:140px}"
        ".header-item .label{font-size:11px;font-weight:600;color:var(--txt);text-transform:uppercase;letter-spacing:.6px}"
        ".header-item b{font-size:18px;font-weight:700;color:var(--txt);letter-spacing:.5px;line-height:1.2}"
        /* [GRID] exactly 4 cards per row; 2 on medium, 1 on small screens */
        ".port-grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:18px}"
        "@media(max-width:1100px){.port-grid{grid-template-columns:repeat(2,minmax(0,1fr))}}"
        "@media(max-width:600px){.port-grid{grid-template-columns:1fr}}"
        ".port-item{position:relative;background:var(--panel);border:2px solid #0f1a2b;border-radius:12px;padding:16px;text-align:left;box-shadow:0 1px 3px rgba(20,22,25,.06);transition:border-color .2s,box-shadow .2s,background .3s,filter .3s}"
        ".port-item:hover{box-shadow:0 3px 10px rgba(20,22,25,.1)}"
        ".port-item.off-gray{background:#e8e8e8!important;border-color:#0f1a2b!important;box-shadow:none}"
        ".port-item.off-gray .port-label,.port-item.off-gray .port-status,.port-item.off-gray .port-current,.port-item.off-gray .port-current .current-value,.port-item.off-gray .port-controls label,.port-item.off-gray .port-controls span{color:#9e9e9e!important}"
        ".port-item.off-gray .port-apply{background:#d0d0d0!important;border-color:#b0b0b0!important;color:#757575!important}"
        ".port-item.off-gray .socket-icon{filter:grayscale(100%);opacity:.65}"
        ".port-item.on-normal{background:var(--panel);border-color:#0f1a2b}"
        ".port-item.pending{opacity:.65;pointer-events:none}"
        ".port-top{display:flex;align-items:center;justify-content:space-between;gap:8px;margin-bottom:12px}"
        ".port-info{display:flex;flex-direction:column;gap:4px;flex:1 1 auto;min-width:0}"
        ".socket-icon{width:84px;height:84px;flex-shrink:0}"
        ".socket-icon svg{width:120%;height:120%}"
        ".socket-icon .outline{stroke-width:3}"
        ".socket-icon .pins{fill:none;stroke-width:3}"
        ".socket-icon.on .outline{stroke:#1E8E3E;stroke-width:4;fill:#D8F0DB}"
        ".socket-icon.on .pins{stroke:#1E8E3E;stroke-width:4}"
        ".socket-icon.on{border:3px solid #1E8E3E;border-radius:12px;padding:4px;box-sizing:border-box}"
        ".socket-icon.off .outline,.socket-icon.off .pins{stroke:#A0A0A0;opacity:1}"
        ".socket-icon.off .fill{fill:#E5E5E5;opacity:.30}"
        ".socket-icon.off{border:3px solid #E5E5E5;border-radius:12px;padding:4px;box-sizing:border-box}"
        ".port-label{font-size:16px;font-weight:700;letter-spacing:.5px;text-transform:uppercase;color:var(--txtdim)}"
        ".port-status{font-size:19px;font-weight:700;letter-spacing:.5px}"
        ".port-status.on{color:var(--green)}"
        ".port-status.off{color:var(--red)}"
        ".port-current{font-size:13px;color:var(--txtdim);margin-top:2px}"
        ".port-current .current-value{font-weight:600;color:var(--txt)}"
        /* blocks: relay / name / threshold */
        ".blk{margin-top:10px;padding-top:10px;border-top:1px solid var(--border)}"
        ".blk-t{font-size:12px;font-weight:800;color:#111;text-transform:uppercase;letter-spacing:.5px;margin-bottom:6px}"
        ".t-relay{color:#111}"
        ".t-name{color:#111}"
        ".t-thr{color:#111}"
        ".t-pwr{font-size:12px;font-weight:800;letter-spacing:.5px;text-transform:uppercase;color:#c2410c}"
        ".port-controls{display:flex;align-items:center;gap:12px}"
        ".port-controls label{display:flex;align-items:center;gap:5px;font-size:13px;font-weight:600;cursor:pointer}"
        ".port-controls input[type=\"radio\"]{accent-color:var(--green);width:16px;height:16px;cursor:pointer}"
        ".port-controls input[type=\"radio\"]:checked+span{color:var(--green)}"
        ".port-controls input[type=\"radio\"][value=\"0\"]:checked+span{color:var(--red)}"
        ".port-controls input[type=\"radio\"][value=\"0\"]{accent-color:var(--red)}"
        ".port-apply{flex:1;min-width:0;padding:8px 0;border:2px solid #9E9E9E;border-radius:6px;font-size:12px;font-weight:700;letter-spacing:.5px;text-transform:uppercase;cursor:pointer;transition:all .2s;background:#C0C0C0;color:#000}"
        ".port-apply:hover{transform:translateY(-1px);box-shadow:0 2px 8px rgba(0,0,0,.15)}"
        ".port-apply:disabled{cursor:not-allowed;opacity:1}"
        ".port-apply.on-state{background:#A5D6A7;border-color:#81C784;color:#1b5e20}"
        ".port-apply.on-state:hover{background:#90C695;border-color:#81C784;color:#1b5e20}"
        ".port-apply.off-state{background:#E0E0E0;border-color:#BDBDBD;color:#424242}"
        ".port-apply.off-state:hover{background:#D5D5D5;border-color:#BDBDBD;color:#424242}"
        ".port-apply.applying{background:#E0E0E0;border-color:#BDBDBD;color:#424242;cursor:wait;animation:pulse 1s infinite}"
        "@keyframes pulse{0%,100%{opacity:1}50%{opacity:.7}}"
        /* name block: full width box, 32 characters visible */
        ".port-name{width:100%;font-size:12px;font-weight:600;color:var(--txt);padding:6px 6px;border:1px solid var(--border);border-radius:4px;background:#fff;font-family:inherit}"
        ".port-name::placeholder{color:#b0b0b0;font-weight:400}"
        ".port-name:disabled{background:#f3f4f6;color:#374151}"
        ".port-name:focus{outline:none;border-color:var(--green);box-shadow:0 0 0 2px rgba(47,158,68,.15)}"
        /* Edit small, Save wide - same look as the threshold buttons */
        ".name-actions{display:flex;gap:6px;margin-top:8px}"
        ".name-btn{padding:8px 12px;border:2px solid #9e9e9e;border-radius:6px;background:#f5f7fa;color:#24415f;font-size:12px;font-weight:700;cursor:pointer}"
        ".name-btn.save{flex:1;padding:8px 0;border-color:#1e88e5;background:#e3f2fd;color:#0d47a1;letter-spacing:.5px;text-transform:uppercase}"
        ".name-btn.save:hover:not(:disabled){background:#d0e7fb}"
        ".name-btn:disabled{opacity:.5;cursor:default}\n");
    WEB_PUTS(pReq, ".thr-row{display:flex;gap:8px}"
        ".thr-row label{flex:1;display:flex;flex-direction:column;gap:3px;font-size:11px;font-weight:600;color:var(--txtdim);text-transform:uppercase;letter-spacing:.4px}"
        ".thr-row input{width:100%;padding:5px 6px;border:1px solid var(--border);border-radius:4px;font-size:13px;font-family:inherit}"
        ".thr-row input:disabled{background:#f3f4f6;color:#4b5563}"
        ".thr-btns{display:flex;gap:6px;margin-top:8px}"
        ".thr-apply{flex:1;padding:8px 0;border:2px solid #1e88e5;border-radius:6px;background:#e3f2fd;color:#0d47a1;font-size:12px;font-weight:700;letter-spacing:.5px;text-transform:uppercase;cursor:pointer}"
        ".thr-apply:hover{background:#d0e7fb}.thr-apply:disabled{opacity:.6;cursor:default}"
        ".thr-edit{padding:8px 12px;border:2px solid #9e9e9e;border-radius:6px;background:#f5f7fa;color:#24415f;font-size:12px;font-weight:700;cursor:pointer}.thr-edit:disabled{opacity:.5;cursor:default}"
        ".thr-msg{font-size:11px;min-height:14px;margin-top:4px;color:var(--txtdim);word-break:break-word}.thr-msg.err{color:var(--red)}"
        ".thr-flag{display:none;margin-top:4px;padding:1px 6px;border-radius:3px;background:#fff3cd;color:#8a6d00;font-size:10px;font-weight:700}.thr-flag.on{display:inline-block}"
        /* Sync button (idle by default; nothing is loaded when the page opens) */
        ".thr-save-bar{display:flex;justify-content:flex-end;align-items:center;gap:10px;padding:10px 0 12px}"
        ".thr-sync{padding:8px 14px;border:2px solid #9e9e9e;border-radius:6px;background:#f5f7fa;color:#24415f;font-size:12px;font-weight:700;letter-spacing:.5px;text-transform:uppercase;cursor:pointer}"
        ".thr-sync:disabled{opacity:.6;cursor:wait}\n");
    /* [ALL] CSS for the ALL ON / ALL OFF buttons */
    WEB_PUTS(pReq, ".all-on,.all-off{padding:8px 14px;border-radius:6px;color:#fff;font-size:12px;font-weight:700;letter-spacing:.5px;text-transform:uppercase;cursor:pointer;border:2px solid}"
        ".all-on{background:#2f9e44;border-color:#1e7e34}.all-on:hover{background:#278a3b}"
        ".all-off{background:#e03131;border-color:#b02525}.all-off:hover{background:#c92a2a}"
        ".all-on:disabled,.all-off:disabled{opacity:.6;cursor:wait}"
        "</style></head>\n");

    /* ===== JavaScript ===== */
    WEB_PUTS(pReq, "<script>\n");
    /* state: lastV = input voltage for the power, ready = first status arrived,
       holds/rT/nT/tT/nOrig/thrOrig = pause-refresh bookkeeping,
       [BUSY] busy = number of running threshold jobs, inflight = a status request is running */
    WEB_PUTS(pReq, "let fetchFlag=true,fetchInterval,lastV=0,ready=false,holds={},rT={},nT={},tT={},nOrig={},thrOrig={},busy=0,inflight=0;"
        "async function getPduData(){if(busy||inflight)return;inflight=1;try{let r=await fetch('/get_pdu_status',{cache:'no-store'});"
        "if(!r.ok)throw new Error(r.status);let d=await r.json(),v=d.v||d.V||0,e=document.getElementById('voltageDisplay');"
        "if(e)e.textContent=v.toFixed(1)+'V';lastV=v;let p=d.p||d.P||[0,0,0,0,0,0,0,0],i=d.i||d.I||[d.I1||0,d.I2||0,d.I3||0,d.I4||0,d.I5||0,d.I6||0,d.I7||0,d.I8||0],t=0;"
        "for(let n=0;n<8;n++){let c=i[n]?i[n]/100:0;t+=c;applyPortState(n+1,p[n]||0,c)}let cl=document.getElementById('currentDisplay');"
        "if(cl){let w=Math.min(v*t,9999.99);cl.textContent=w.toFixed(2).padStart(5,'0')+' W'}"
        "if(!ready){ready=true;setCtl(true)}}catch(x){console.error('PDU:',x)}finally{inflight=0}}"
        "function editPortName(port){let el=document.getElementById('port-name-'+port),eb=document.getElementById('name-edit-'+port),sb=document.getElementById('name-save-'+port);"
        "if(!el)return;nOrig[port]=el.value;el.disabled=false;el.focus();el.select();if(eb)eb.disabled=true;if(sb)sb.disabled=false;nameTouch(port)}"
        "async function savePortName(port){let el=document.getElementById('port-name-'+port),eb=document.getElementById('name-edit-'+port),sb=document.getElementById('name-save-'+port);"
        "if(!el||el.disabled||!sb||sb.disabled)return;let name=el.value.slice(0,32);el.value=name;sb.disabled=true;sb.textContent='Saving...';clearTimeout(nT[port]);"
        "try{let u=`/set_pdu_name?port=${port}&name=${encodeURIComponent(name)}`,r=await fetch(u,{cache:'no-store'});let t=(await r.text()).trim();"
        "if(!r.ok||t!=='OK')throw new Error(t||r.status);el.disabled=true;el.title=name;nOrig[port]=name;if(eb)eb.disabled=false;sb.textContent='Saved';el.style.borderColor='#2f9e44';release('n'+port);"
        "setTimeout(()=>{sb.textContent='Save';el.style.borderColor=''},1200)}catch(e){console.error('save name:',e);sb.disabled=false;sb.textContent='Retry';el.style.borderColor='#e03131';nameTouch(port)}}"
        "function applyPortState(n,st,cur){let s=document.getElementById(`socket-${n}`),sS=document.getElementById(`port-status-${n}`),"
        "it=document.getElementById(`port-item-${n}`),rO=document.getElementById(`radio-on-${n}`),rF=document.getElementById(`radio-off-${n}`),"
        "b=document.getElementById(`apply-btn-${n}`),cd=document.getElementById(`current-display-${n}`);if(!s)return;"
        "if(cd)cd.textContent=(cur||0).toFixed(2)+'A';"
        "let pd=document.getElementById(`power-display-${n}`);if(pd)pd.textContent=((cur||0)*lastV).toFixed(2).padStart(5,'0')+' W';"
        "let h=holds['r'+n];"
        "if(st===1){if(sS){sS.textContent='ON';sS.className='port-status on'}if(it)it.className='port-item on-normal';"
        "if(rO&&!h)rO.checked=true;if(rF&&!h)rF.checked=false;if(b){b.textContent='Apply';b.className='port-apply on-state'};"
        "s.className=cur>0.01?'socket-icon on':'socket-icon off';s.dataset.state='on'}"
        "else{s.className='socket-icon off';s.dataset.state='off';if(sS){sS.textContent='OFF';sS.className='port-status off'};"
        "if(it)it.className='port-item off-gray';if(rO&&!h)rO.checked=false;if(rF&&!h)rF.checked=true;"
        "if(b){b.textContent='Apply';b.className='port-apply off-state'}}}"
        "async function applyPort(n){let s=document.getElementById(`socket-${n}`),b=document.getElementById(`apply-btn-${n}`),"
        "it=document.getElementById(`port-item-${n}`),rO=document.getElementById(`radio-on-${n}`);"
        "if(!s||!b||b.disabled)return;clearTimeout(rT[n]);let rm=document.getElementById('relay-msg-'+n);if(rm)rm.textContent='';"
        "let ns=(rO&&rO.checked)?1:0,cv=(s.dataset.state==='on')?1:0;"
        "if(ns===cv){release('r'+n);b.textContent='Already Set';let sc=ns===1?'on-state':'off-state';"
        "setTimeout(()=>{b.textContent='Apply';b.className='port-apply '+sc},10000);return}"
        "hold('r'+n);let as=Date.now(),ok=true;fetchFlag=false;if(it)it.classList.add('pending');b.disabled=true;"
        "b.textContent='Applying...';b.className='port-apply applying';"
        "let c=new AbortController(),tid=setTimeout(()=>c.abort(),5000);"
        "try{let u=`/set_port${n}?state=${ns}`,t0=Date.now(),r=await fetch(u,{cache:'no-store',signal:c.signal});"
        "if(!r.ok)throw new Error(r.status);let el=Date.now()-t0;if(el<1000)await new Promise(x=>setTimeout(x,1000-el));"
        "await r.text();applyPortState(n,ns,0)}catch(e){clearTimeout(tid);ok=false;"
        "b.textContent=e.name==='AbortError'?'Timeout - Retry':'Failed - Retry';b.className='port-apply'}"
        "finally{clearTimeout(tid);if(ok)for(let i=0;i<5;i++){if((s.dataset.state==='on'?1:0)===ns)break;"
        "if(i<4)await new Promise(r=>setTimeout(r,350))}let te=Date.now()-as;if(te<3000)await new Promise(r=>setTimeout(r,2000-te));"
        "if(ok){b.textContent='Apply';let sc=ns===1?'on-state':'off-state';b.className='port-apply '+sc}"
        "if(it)it.classList.remove('pending');b.disabled=false;release('r'+n);fetchFlag=true}}"
        "function startTimer(){fetchInterval=setInterval(()=>{if(fetchFlag&&!held())getPduData()},5000)}\n");
    /* [HOLD] any user action pauses the auto refresh.
       hold(k)/release(k): k = 'r<n>' relay, 'n<n>' name edit, 't<n>' threshold edit. */
    WEB_PUTS(pReq, "function hold(k){holds[k]=1}function release(k){delete holds[k]}function held(){for(let k in holds)return true;return false}"
        "function radioTouch(n){let m=document.getElementById('relay-msg-'+n);if(m){m.className='thr-msg';m.textContent='Press Apply within 10 s'}"
        "hold('r'+n);clearTimeout(rT[n]);rT[n]=setTimeout(function(){radioRevert(n)},10000)}"
        "function radioRevert(n){let s=document.getElementById('socket-'+n),rO=document.getElementById('radio-on-'+n),rF=document.getElementById('radio-off-'+n),m=document.getElementById('relay-msg-'+n),on;"
        "if(!s)return;on=s.dataset.state==='on';if(rO)rO.checked=on;if(rF)rF.checked=!on;release('r'+n);"
        "if(m){m.className='thr-msg err';m.textContent='Change not applied';setTimeout(function(){if(m.textContent==='Change not applied')m.textContent=''},4000)}}"
        "function nameTouch(p){hold('n'+p);clearTimeout(nT[p]);nT[p]=setTimeout(function(){nameCancel(p)},60000)}"
        "function nameCancel(p){let el=document.getElementById('port-name-'+p),eb=document.getElementById('name-edit-'+p),sb=document.getElementById('name-save-'+p);"
        "if(el&&!el.disabled){el.value=(nOrig[p]!==undefined)?nOrig[p]:'';el.disabled=true;el.style.borderColor='';if(eb)eb.disabled=false;if(sb){sb.disabled=true;sb.textContent='Save'}}release('n'+p)}"
        "function thrTouch(n){hold('t'+n);clearTimeout(tT[n]);tT[n]=setTimeout(function(){thrCancel(n)},10000);holdUart()}"
        "function thrCancel(n){let a=document.getElementById('thr-min-'+n),z=document.getElementById('thr-max-'+n),m=document.getElementById('thr-msg-'+n);"
        "clearTimeout(tT[n]);if(a&&!a.disabled){if(thrOrig[n]){a.value=thrOrig[n][0];if(z)z.value=thrOrig[n][1]}thrLock(n,true);if(m){m.className='thr-msg';m.textContent='Edit cancelled'}}"
        "release('t'+n);unlockAll();freeUart()}\n");
    /* threshold helpers: lock/unlock, UNSAVED badges, [BUSY] begin/end, command + wait for the MCU reply.
       thrCmd: ONE send, then poll every 300 ms; returns the reply text as soon as it holds the wanted
       word, FAIL, ERR or TIMEOUT. No automatic resend (a second SET confused MCU1). Returns '' when
       nothing arrived within ms.
       [EDITLOCK] Threshold Edit locks every other control of the page (lockAll) and asks the switch to
       keep GET_STATUS / GET_RTC off the UART (/uart_hold). 10 s without typing cancels the edit,
       restores the old values, unlocks the page and gives the UART back (freeUart). */
    WEB_PUTS(pReq, "let thrLoaded=true,lastThr='',uiLock=0,lastHold=0;"
        "function sleep(ms){return new Promise(r=>setTimeout(r,ms))}"
        "function holdUart(){let t=Date.now();if(t-lastHold<4000)return;lastHold=t;fetch('/uart_hold?sec=12',{cache:'no-store'}).catch(function(){})}"
        "function freeUart(){lastHold=0;fetch('/uart_hold?sec=0',{cache:'no-store'}).catch(function(){}).then(function(){if(!held()&&fetchFlag)getPduData()})}"
        "async function thrBegin(){busy++;fetchFlag=false;holdUart();for(let i=0;i<8&&inflight;i++)await sleep(250)}"
        "function thrEnd(){busy--;if(busy<0)busy=0;if(!busy)fetchFlag=true}"
        "function dis(i,v){let x=document.getElementById(i);if(x)x.disabled=v}"
        "function lockAll(ex){uiLock=1;setCtl(false);dis('thr-sync',true);"
        "for(let n=1;n<=8;n++){dis('name-edit-'+n,true);dis('name-save-'+n,true);dis('radio-on-'+n,true);dis('radio-off-'+n,true);"
        "if(n!==ex){dis('thr-edit-'+n,true);dis('thr-btn-'+n,true)}}}"
        "function unlockAll(){uiLock=0;setCtl(true);dis('thr-sync',false);"
        "for(let n=1;n<=8;n++){dis('name-edit-'+n,false);dis('name-save-'+n,true);dis('radio-on-'+n,false);dis('radio-off-'+n,false);dis('thr-edit-'+n,false);dis('thr-btn-'+n,true)}}"
        "function thrLock(n,lk){let a=document.getElementById('thr-min-'+n),z=document.getElementById('thr-max-'+n),e=document.getElementById('thr-edit-'+n),b=document.getElementById('thr-btn-'+n);"
        "if(a)a.disabled=lk;if(z)z.disabled=lk;if(b)b.disabled=lk;if(e){e.disabled=false;e.textContent=lk?'Edit':'Cancel'}}\n");
    WEB_PUTS(pReq, "function editThr(n){let a=document.getElementById('thr-min-'+n),z=document.getElementById('thr-max-'+n),m=document.getElementById('thr-msg-'+n);"
        "if(a&&!a.disabled){thrCancel(n);return}"
        "if(!thrLoaded||busy||uiLock||!fetchFlag)return;"
        "for(let k=1;k<=8;k++){if(holds['n'+k])nameCancel(k);if(holds['r'+k]){clearTimeout(rT[k]);radioRevert(k)}}"
        "lockAll(n);thrLock(n,false);if(a&&z)thrOrig[n]=[a.value,z.value];"
        "if(m){m.className='thr-msg';m.textContent='Editing: cancels after 10 s without changes'}"
        "lastHold=0;thrTouch(n);if(a)a.focus()}"
        "function thrFlags(mask){for(let n=1;n<=8;n++){let f=document.getElementById('thr-flag-'+n);if(f)f.className='thr-flag'+(((mask>>(n-1))&1)?' on':'')}}"
        "async function thrCmd(url,ok,ms,el,lab){try{await fetch(url,{cache:'no-store'})}catch(e){return ''}"
        "let t0=Date.now(),s='';"
        "while(Date.now()-t0<ms){await sleep(Math.min(300,ms-(Date.now()-t0)));s='';"
        "if(el)el.textContent=lab+' '+((Date.now()-t0)/1000).toFixed(1)+' s';"
        "try{let q=await fetch('/get_threshold_result',{cache:'no-store'});if(!q.ok)continue;s=(await q.text()).trim()}catch(e){continue}"
        "if(!s||s==='{}')continue;lastThr=s;"
        "if(s.indexOf(ok)>=0||s.indexOf('FAIL')>=0||s.indexOf('ERR')>=0||s.indexOf('TIMEOUT')>=0)return s}return ''}\n");
    /* [UI3][FIXED TIME] ONE button, ONE job at a time, about 5 s for the MCU1 part:
       Step 1  send P:n MIN MAX      -> wait up to 2 s for PENDING
       Step 2  send SAVE             -> wait up to 2 s for SAVE OK
       Check   only when a reply was missing: ONE read-back (THR_GET, up to 1 s). It counts when it
               shows the same MIN/MAX and U = 0.
       No automatic retry. Not confirmed -> "press Apply again" (the edit stays open).
       After success: 1 s quiet, then the flash copy (UART quiet), then the page is unlocked. */
    WEB_PUTS(pReq, "async function readThr1(n,ms){try{await fetch('/get_threshold_result?get='+n,{cache:'no-store'})}catch(e){return null}"
        "let t0=Date.now();"
        "while(Date.now()-t0<ms){await sleep(250);let s='';"
        "try{let q=await fetch('/get_threshold_result',{cache:'no-store'});if(!q.ok)continue;s=(await q.text()).trim()}catch(e){continue}"
        "if(!s||s==='{}')continue;let o;try{o=JSON.parse(s)}catch(e){continue}"
        "if(o.T===n&&o.R===1)return o}return null}"
        "function thrSame(r,lo,hi){return !!r&&!r.E&&r.V===1&&r.MIN===lo&&r.MAX===hi}\n");
    WEB_PUTS(pReq, "async function applyThr(n){let a=document.getElementById('thr-min-'+n),z=document.getElementById('thr-max-'+n),b=document.getElementById('thr-btn-'+n),m=document.getElementById('thr-msg-'+n),f=document.getElementById('thr-flag-'+n),e=document.getElementById('thr-edit-'+n);"
        "if(!a||!z||!b||!m||b.disabled||busy)return;let lo=Math.round(parseFloat(a.value)),hi=Math.round(parseFloat(z.value));"
        "if(isNaN(lo)||isNaN(hi)||lo<0||hi>3000||lo>=hi){m.className='thr-msg err';m.textContent='MIN must be below MAX (0 - 3000 W)';thrTouch(n);return}"
        "clearTimeout(tT[n]);a.disabled=true;z.disabled=true;b.disabled=true;if(e)e.disabled=true;b.textContent='Waiting...';m.className='thr-msg';lastThr='';"
        "await thrBegin();"
        "let T0=Date.now(),fin=false,t1='',t2='',r=null,sec=function(){return ((Date.now()-T0)/1000).toFixed(1)};"
        "try{"
        "m.textContent='Step 1/2: sending to MCU1...';"
        "t1=await thrCmd(`/set_threshold?port=${n}&min=${lo}&max=${hi}`,'PENDING',2000,m,'Step 1/2: waiting for MCU1');"
        "if(t1&&t1.indexOf('PENDING')<0){m.className='thr-msg err';m.textContent='MCU1 refused: '+t1.slice(0,50)+' - press Apply again';thrLock(n,false);thrTouch(n);return}"
        "if(f)f.className='thr-flag on';"
        "t2=await thrCmd('/save_threshold','SAVE OK',2000,m,'Step 2/2: saving in MCU1');"
        "if(t2&&t2.indexOf('SAVE OK')<0){m.className='thr-msg err';m.textContent='Applied in MCU1 but save failed: '+t2.slice(0,50)+' - press Apply again';thrLock(n,false);thrTouch(n);return}"
        "let good=(t1.indexOf('PENDING')>=0&&t2.indexOf('SAVE OK')>=0);"
        "if(!good){m.textContent='Checking MCU1...';r=await readThr1(n,Math.min(1000,Math.max(600,5000-(Date.now()-T0))));good=thrSame(r,lo,hi)&&!r.U}"
        "if(!good){m.className='thr-msg err';m.textContent='Not confirmed by MCU1 after '+sec()+' s - press Apply again';thrLock(n,false);thrTouch(n);return}"
        "fin=true;thrFlags(0);thrLock(n,true);dis('thr-edit-'+n,true);release('t'+n);"
        "m.className='thr-msg';m.textContent='Applied and saved ('+sec()+' s)';"
        "await sleep(1000);let fk=await thrStore(n,lo,hi);"
        "if(!fk){m.className='thr-msg err';m.textContent='Saved in MCU1, flash copy failed'}"
        "unlockAll()}"
        "catch(x){m.className='thr-msg err';m.textContent='Error: '+x.message+' - press Apply again';thrLock(n,false);thrTouch(n)}"
        "finally{b.innerHTML='Apply &amp; Save';thrEnd();if(fin)freeUart()}}\n");
    /* flash copy + manual sync. The page already shows the flash values; Sync reads
       every outlet from MCU1 (one request per outlet, E != 0 = damaged -> asked again,
       3 tries). Flash is written only AFTER all 8 reads, one outlet at a time.
       E bits: 1 T, 2 MIN, 4 MAX, 8 U, 16 V, 32 no closing brace. */
    WEB_PUTS(pReq, "function thrShow(n,j){let mn=document.getElementById('thr-min-'+n),mx=document.getElementById('thr-max-'+n),f=document.getElementById('thr-flag-'+n),"
        "vk=(j.V===1)||(j.E&16);"
        "if(mn)mn.value=(vk&&!(j.E&2))?j.MIN:'';if(mx)mx.value=(vk&&!(j.E&4))?j.MAX:'';"
        "if(f)f.className='thr-flag'+((j.U&&!(j.E&8))?' on':'')}"
        "async function thrStore(n,lo,hi){try{let r=await fetch(`/set_pdu_name?port=${n}&min=${lo}&max=${hi}`,{cache:'no-store'});return (await r.text()).trim()==='OK'}catch(e){return false}}\n");
    WEB_PUTS(pReq, "async function syncThr(){let b=document.getElementById('thr-sync'),t=document.getElementById('thr-sync-txt'),msg=document.getElementById('thr-save-msg'),dmg=[],got=[],bad=[];"
        "if(!b||b.disabled||uiLock||busy)return;lockAll(0);if(msg){msg.className='thr-msg';msg.textContent=''}"
        "await thrBegin();"
        "try{for(let n=1;n<=8;n++){let best=null;if(t)t.textContent='Reading '+n+'/8';"
        "for(let k=0;k<3;k++){"
        "try{await fetch('/get_threshold_result?get='+n,{cache:'no-store'})}catch(e){await sleep(200);continue}"
        "let j=null;"
        "for(let i=0;i<5&&!j;i++){await sleep(500);let s='';"
        "try{let q=await fetch('/get_threshold_result',{cache:'no-store'});if(!q.ok)continue;s=(await q.text()).trim()}catch(e){continue}"
        "if(!s||s==='{}')continue;let o;try{o=JSON.parse(s)}catch(e){continue}"
        "if(o.T===n&&o.R===1)j=o}"
        "if(j){best=j;if(!j.E)break}}"
        "if(!best)throw new Error('outlet '+n+' no reply');"
        "thrShow(n,best);if(!best.E&&best.V)got.push([n,best.MIN,best.MAX]);else dmg.push(n)}"
        "if(t)t.textContent='Saving to flash';await sleep(1500);"
        "for(let q=0;q<got.length;q++){let ok=await thrStore(got[q][0],got[q][1],got[q][2]);if(!ok)bad.push(got[q][0]);await sleep(300)}"
        "if(msg){if(dmg.length||bad.length){msg.className='thr-msg err';msg.textContent=(dmg.length?('Outlet '+dmg.join(',')+': not stored (no value in MCU1 or damaged reply). '):'')+(bad.length?('Outlet '+bad.join(',')+': flash write failed'):'')}else{msg.textContent='Synced and saved to flash'}}}"
        "catch(e){if(msg){msg.className='thr-msg err';msg.textContent='Sync failed: '+e.message}}"
        "finally{if(t)t.textContent='Sync from MCU1';thrEnd();unlockAll();freeUart()}}\n");
    /* Outlet Apply / All ON / All OFF are enabled as soon as the first status line is in
       (or after the first polls at the latest). */
    WEB_PUTS(pReq, "function setCtl(on){if(on&&uiLock)return;let a=document.getElementById('all-on-btn'),f=document.getElementById('all-off-btn');"
        "if(a)a.disabled=!on;if(f)f.disabled=!on;for(let n=1;n<=8;n++){let b=document.getElementById('apply-btn-'+n);if(b)b.disabled=!on}}"
        "async function bootStatus(){try{if(window.schedBoot)await window.schedBoot()}catch(e){}for(let i=0;i<8&&fetchFlag&&!held();i++){await getPduData();await sleep(400)}setCtl(true);startTimer()}"
        "document.addEventListener('DOMContentLoaded',function(){bootStatus()});\n");
    /* [ALL] ALL ON / ALL OFF: send the command, then refresh the status a few times
       (ALL ON takes about 7 s because MCU1 switches the relays on one by one) */
    WEB_PUTS(pReq, "async function allSet(on){setCtl(false);fetchFlag=false;"
        "for(let n=1;n<=8;n++){clearTimeout(rT[n]);release('r'+n);let rm=document.getElementById('relay-msg-'+n);if(rm)rm.textContent=''}"
        "try{await fetch(on?'/set_all_on':'/set_all_off',{cache:'no-store'})}catch(e){console.error('all:',e)}"
        "let n=on?9:3;for(let i=0;i<n;i++){await new Promise(r=>setTimeout(r,3000));await getPduData()}"
        "fetchFlag=true;setCtl(true)}\n");
    WEB_PUTS(pReq, "</script>\n");

    WEB_PUTS(pReq, "<body><div class=\"container\"><div class=\"header\">"
        "<div class=\"page-title\"><span class=\"ico\">&#9889;</span>PDU Rack 8 &mdash; Control Panel</div>"
        "<div class=\"header-right\">"
        "<span class=\"header-item\"><span class=\"label\">INPUT VOLTAGE</span><b id=\"voltageDisplay\">0.0V</b></span>"
        "<span class=\"header-item\"><span class=\"label\">TOTAL POWER</span><b id=\"currentDisplay\">00.00 W</b></span>");
    /* [ALL] ALL ON / ALL OFF buttons */
    WEB_PUTS(pReq, "<span class=\"header-item\"><button id=\"all-on-btn\" class=\"all-on\" onclick=\"allSet(1)\" disabled>All ON</button></span>"
        "<span class=\"header-item\"><button id=\"all-off-btn\" class=\"all-off\" onclick=\"if(confirm('Turn ALL outlets OFF?'))allSet(0)\" disabled>All OFF</button></span>");
    /* idle Sync button + message line (thresholds are already filled in from flash) */
    WEB_PUTS(pReq, "</div></div><div class=\"thr-save-bar\"><span id=\"thr-save-msg\" class=\"thr-msg\"></span><button id=\"thr-sync\" class=\"thr-sync\" onclick=\"syncThr()\" title=\"Read the thresholds from MCU1 and store them in flash\"><span id=\"thr-sync-txt\">Sync from MCU1</span></button></div><div class=\"port-grid\">\n");
    for (port = 1; port <= 8; port++) {
        uint16 mn = 0, mx = 0;
        uint8  have;

        /* split into small calls (each < 256 bytes after expansion) and pass
         * the exact number of %d arguments */

        /* card header: label, status, power, socket icon */
        WEB_PRINTF(pReq, "<div id=\"port-item-%d\" class=\"port-item off-gray\"><div class=\"port-top\"><div class=\"port-info\">", port);
        WEB_PRINTF(pReq, "<div class=\"port-label\">Outlet %d</div>", port);
        WEB_PRINTF(pReq, "<div id=\"port-status-%d\" class=\"port-status off\">OFF</div>", port);
        /* [NOCUR] Current line hidden on request (the JS skips it because the element is missing)
        WEB_PRINTF(pReq, "<div class=\"port-current\">Current: <span id=\"current-display-%d\" class=\"current-value\">0.00A</span></div>", port);
        */
        /* [PWR] per-outlet power line */
        WEB_PRINTF(pReq, "<div class=\"port-current\"><span class=\"t-pwr\">Power:</span> <span id=\"power-display-%d\" class=\"current-value\">00.00 W</span></div>", port);
        WEB_PRINTF(pReq, "</div><div id=\"socket-%d\" class=\"socket-icon off\" data-state=\"off\">", port);
        WEB_PUTS(pReq, "<svg viewBox=\"0 0 120 120\">" "<rect class=\"outline fill\" x=\"5\" y=\"5\" width=\"90\" height=\"90\" rx=\"15\" ry=\"15\"/>" "<rect class=\"pins\" x=\"43\" y=\"10\" width=\"14\" height=\"30\" rx=\"3\"/>" "<rect class=\"pins\" x=\"20\" y=\"58\" width=\"16\" height=\"28\" rx=\"3\"/>" "<rect class=\"pins\" x=\"64\" y=\"58\" width=\"16\" height=\"28\" rx=\"3\"/>" "</svg></div></div>");

        /* BLOCK 1: relay - ON / OFF and Apply side by side */
        WEB_PUTS(pReq, "<div class=\"blk\"><div class=\"blk-t t-relay\">Relay</div><div class=\"port-controls\">");
        WEB_PRINTF(pReq, "<label><input type=\"radio\" name=\"port-%d-state\" id=\"radio-on-%d\" value=\"1\" onchange=\"radioTouch(%d)\"> <span>ON</span></label>", port, port, port);
        WEB_PRINTF(pReq, "<label><input type=\"radio\" name=\"port-%d-state\" id=\"radio-off-%d\" value=\"0\" onchange=\"radioTouch(%d)\" checked> <span>OFF</span></label>", port, port, port);
        WEB_PRINTF(pReq, "<button id=\"apply-btn-%d\" class=\"port-apply off-state\" onclick=\"applyPort(%d)\" disabled>Apply</button></div>", port, port);
        WEB_PRINTF(pReq, "<div id=\"relay-msg-%d\" class=\"thr-msg\"></div></div>", port);

        /* BLOCK 2: name (from flash) - 32 character box, small Edit + wide Save */
        WEB_PUTS(pReq, "<div class=\"blk\"><div class=\"blk-t t-name\">Name (max 32 characters)</div>");
        WEB_PRINTF(pReq, "<input id=\"port-name-%d\" class=\"port-name\" type=\"text\" maxlength=\"32\" placeholder=\"Name (max 32 chars)\" oninput=\"nameTouch(%d)\" disabled value=\"", port, port);
        pdu_html_attr(pReq, (const char *)pdu_names[port - 1]);
        WEB_PUTS(pReq, "\">");
        WEB_PRINTF(pReq, "<div class=\"name-actions\"><button type=\"button\" id=\"name-edit-%d\" class=\"name-btn\" onclick=\"editPortName(%d)\">Edit</button>", port, port);
        WEB_PRINTF(pReq, "<button type=\"button\" id=\"name-save-%d\" class=\"name-btn save\" onclick=\"savePortName(%d)\" disabled>Save</button></div></div>", port, port);

        /* BLOCK 3: threshold (from flash) - whole watts 0..3000, small Edit + wide Apply & Save */
        have = (sal_flash_pdu_thr_get((uint8)port, &mn, &mx) == SAL_ERR_SUCCESS) ? 1 : 0;
        WEB_PUTS(pReq, "<div class=\"blk\"><div class=\"blk-t t-thr\">Threshold (W)</div>");
        WEB_PRINTF(pReq, "<div class=\"thr-row\"><label>Min<input id=\"thr-min-%d\" type=\"number\" step=\"1\" min=\"0\" max=\"3000\" placeholder=\"&mdash;\" oninput=\"thrTouch(%d)\" disabled", port, port);
        if (have) WEB_PRINTF(pReq, " value=\"%d\"", (int)mn);
        WEB_PUTS(pReq, "></label>");
        WEB_PRINTF(pReq, "<label>Max<input id=\"thr-max-%d\" type=\"number\" step=\"1\" min=\"0\" max=\"3000\" placeholder=\"&mdash;\" oninput=\"thrTouch(%d)\" disabled", port, port);
        if (have) WEB_PRINTF(pReq, " value=\"%d\"", (int)mx);
        WEB_PUTS(pReq, "></label></div>");
        WEB_PRINTF(pReq, "<div class=\"thr-btns\"><button id=\"thr-edit-%d\" class=\"thr-edit\" onclick=\"editThr(%d)\">Edit</button>", port, port);
        WEB_PRINTF(pReq, "<button id=\"thr-btn-%d\" class=\"thr-apply\" onclick=\"applyThr(%d)\" disabled>Apply &amp; Save</button></div>", port, port);
        WEB_PRINTF(pReq, "<div id=\"thr-msg-%d\" class=\"thr-msg\"></div><span id=\"thr-flag-%d\" class=\"thr-flag\">UNSAVED</span></div></div>\n", port, port);
    }
    WEB_PUTS(pReq, "</div></div>\n");

    /* [SCHED] Per-outlet schedule on every outlet card.
       Reads /get_rtc_time (about 5 s after load, then every 60 s) and shows for each outlet:
         ON  hh:mm  in dark green
         OFF hh:mm  in dark red
       The reply carries  "ON":[8]  and  "OFF":[8]  (one value per outlet):
         value 0 = not set / cancelled, else 1 + HH*60 + MM.
       Why only every 60 s: /get_rtc_time clears the status poll flag and the status
       request clears the clock flag, so a slow refresh keeps the dashboard status
       updates from being starved.
       No % character below, so it is safe inside WEB_PUTS. */
    WEB_PUTS(pReq,
        "<style>"
        ".sch{margin-top:8px;font-size:13px;font-weight:700;line-height:1.6}"
        ".sch b{display:block;font-size:12px;letter-spacing:.5px;text-transform:uppercase;color:#111;font-weight:800;margin-bottom:3px}"
        ".sch div{white-space:nowrap}"
        ".sch .on{color:#14532d;font-weight:800}"
        ".sch .off{color:#991b1b;font-weight:800}"
        ".sch .nl{color:var(--txtdim);font-weight:400}"
        "</style>"
        "<script>"
        "(function(){"
        "var tries=0,drawn=0;"
        "function p2(n){return (n<10?'0':'')+n}"
        "function tm(v){var x=v-1;return p2(Math.floor(x/60))+':'+p2(x%60)}"
        "function okArr(a){if(!a||a.length!=8)return false;for(var i=0;i<8;i++)if(!(a[i]>=0&&a[i]<=1440))return false;return true}"
        "function ok(j){return !!j&&okArr(j.ON)&&okArr(j.OFF)}"
        "function draw(j){"
        "var n,inp,box,d,on,off,h;drawn=1;"
        "for(n=1;n<=8;n++){"
        "inp=document.getElementById('port-status-'+n);if(!inp)continue;"
        "box=inp.parentNode;d=document.getElementById('sch-'+n);"
        "if(!d){d=document.createElement('div');d.id='sch-'+n;box.appendChild(d)}"
        "on=j.ON[n-1];off=j.OFF[n-1];"
        "d.className='sch';"
        "h='<b>Schedule</b>';"
        "h+=(on>0)?'<div class=on>ON &nbsp;'+tm(on)+'</div>':'<div class=nl>ON &nbsp;not set</div>';"
        "h+=(off>0)?'<div class=off>OFF '+tm(off)+'</div>':'<div class=nl>OFF not set</div>';"
        "d.innerHTML=h;"
        "}"
        "}"
        "function get(){return fetch('/get_rtc_time',{cache:'no-store'}).then(function(r){if(!r.ok)throw 0;return r.json();});}"
        /* first load: runs BEFORE the status polling starts (bootStatus waits for it), because a
           status request switches the MCU2 clock polling off again */
        "window.schedBoot=function(){var k=0;"
        "function step(){return get().then(function(j){if(!ok(j))throw 0;draw(j)})"
        ".catch(function(){if(++k<6)return new Promise(function(r){setTimeout(r,700)}).then(step)})}"
        "return step()};"
        "function load(){if(typeof held==='function'&&(held()||busy||!fetchFlag)){setTimeout(load,5000);return}"
        "get().then(function(j){if(!ok(j))throw 0;tries=0;draw(j);setTimeout(load,60000)})"
        ".catch(function(){if(++tries<10)setTimeout(load,2000);else{tries=0;setTimeout(load,60000)}})}"
        "setTimeout(function(){if(drawn)setTimeout(load,55000);else load()},5000);"
        "})();"
        "</script>");

    WEB_PUTS(pReq, "</body></html>\n");
    WEB_END(pReq);
    return SUCCESS;
}

/* ==================================================================
 *  [ALL] ALL ON / ALL OFF handlers
 *  GET /set_all_on   -> printf("ALL_ON")  -> MCU2 -> "set-all:255" -> MCU1
 *                       (MCU1 turns the relays on one by one, 1 s apart)
 *  GET /set_all_off  -> printf("ALL_OFF") -> MCU2 -> "set-all:0"   -> MCU1
 *                       (MCU1 turns all relays off at once)
 *  Defined HERE (not in web_user.c): do not define them twice.
 *  The routes are in html_api.c (GET section).
 * ================================================================== */
extern void uart_cmd_arm(uint8 sec);

int32 set_all_on_handler(struct http_request_s *pReq)
{
    uart_cmd_arm(1);
    printf("ALL_ON\r\n");
    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");
    WEB_PUTS(pReq, "{\"status\":\"sent\",\"all\":1}");
    WEB_END(pReq);
    return SUCCESS;
}

int32 set_all_off_handler(struct http_request_s *pReq)
{
    uart_cmd_arm(1);
    printf("ALL_OFF\r\n");
    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");
    WEB_PUTS(pReq, "{\"status\":\"sent\",\"all\":0}");
    WEB_END(pReq);
    return SUCCESS;
}

int32 get_pdu_names(struct http_request_s *pReq)
{
    int i;

    /* Reload from non-volatile Flash whenever the browser requests names. */
    if (sal_flash_pdu_names_get((uint8 far *)pdu_names) != SAL_ERR_SUCCESS)
        memset(pdu_names, 0, sizeof(pdu_names));

    WEB_BEGIN(pReq); WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");
    WEB_PUTS(pReq, "{\"n\":[");
    for(i = 0; i < PDU_NUM_PORTS; i++)
    {
        if(i) WEB_PUTS(pReq, ",");
        pdu_json_write_string(pReq, (const char *)pdu_names[i]);
    }
    WEB_PUTS(pReq, "]}"); WEB_END(pReq); return SUCCESS;
}

/*
 *  GET /set_pdu_name?port=n&name=...        -> save the outlet name (flash)
 *  GET /set_pdu_name?port=n&min=x&max=y     -> save the outlet threshold (flash)
 *  (the threshold form reuses this route, so html_api.c needs no new route)
 */
int32 set_pdu_name(struct http_request_s *pReq)
{
    char port_buf[8] = {0}, name_enc[128] = {0};
    char name_dec[PDU_NAME_MAX_LEN + 1] = {0};
    char old_name[PDU_NAME_MAX_LEN + 1] = {0};
    int port = 0, i, save_ok = 0, has_name = 0, tmin = -1, tmax = -1;

    if(pdu_get_query_str(pReq, "port", port_buf, sizeof(port_buf)))
        port = atoi(port_buf);

    if(pdu_get_query_str(pReq, "name", name_enc, sizeof(name_enc)))
    {
        pdu_url_decode(name_enc, name_dec, sizeof(name_dec));
        has_name = 1;
    }

    name_dec[PDU_NAME_MAX_LEN] = '\0';

    /* optional threshold pair (port_buf is reused, port is already parsed) */
    if(pdu_get_query_str(pReq, "min", port_buf, sizeof(port_buf))) tmin = atoi(port_buf);
    if(pdu_get_query_str(pReq, "max", port_buf, sizeof(port_buf))) tmax = atoi(port_buf);

    WEB_BEGIN(pReq); WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: text/plain");
    WEB_HEADER(pReq, "Cache-Control: no-cache");

    if(port >= 1 && port <= PDU_NUM_PORTS)
    {
        if(has_name)
        {
            /* Keep old RAM value so a failed Flash save does not show false success. */
            for(i = 0; i <= PDU_NAME_MAX_LEN; i++)
                old_name[i] = pdu_names[port - 1][i];

            for(i = 0; i <= PDU_NAME_MAX_LEN; i++)
                pdu_names[port - 1][i] = name_dec[i];

            if(sal_flash_pdu_names_set((uint8 far *)pdu_names) == SAL_ERR_SUCCESS)
                save_ok = 1;
            else
            {
                for(i = 0; i <= PDU_NAME_MAX_LEN; i++)
                    pdu_names[port - 1][i] = old_name[i];
            }
        }
        else if(tmin >= 0 && tmax >= 0)
        {
            save_ok = pdu_thr_store(port, tmin, tmax);
        }
    }

    WEB_PUTS(pReq, save_ok ? "OK" : "ERR");

    WEB_END(pReq);
    return SUCCESS;
}

uint8 far Get_Response_RTC[176];   /* longest GET_RTC line = 165 chars + NUL (was 234: memory full, L107) */
extern uint8 start_pdu_status;
uint8 start_rtc_data = 0;
/* Age of the stored RTC line, taken from the system seconds counter current_time
   (declared at the top of this file). No change in the 1-second tick is needed. */
uint32 rtc_rx_time = 0;   /* current_time when the line arrived */
uint8  rtc_have    = 0;   /* 1 = Get_Response_RTC holds a line */
uint8 start_alarm_data = 0;

/* current_time is 4 bytes on an 8-bit CPU: read it twice until both reads agree */
static uint32 rtc_now(void)
{
    uint32 a, b;
    do { a = current_time; b = current_time; } while (a != b);
    return a;
}

/* Called when a schedule is set or cancelled: the stored GET_RTC line is now old,
   so get_rtc_time() returns an empty body until MCU2 sends a fresh line. */
void rtc_cache_invalidate(void)
{
    rtc_have = 0;
}

//uint8 far Get_Response_ALARM[64];



void Copy_RTC_DATA(uint8* tempData)
{
		strncpy((char*)Get_Response_RTC, (char*)tempData, sizeof(Get_Response_RTC) - 1);
		Get_Response_RTC[sizeof(Get_Response_RTC) - 1] = '\0';
		rtc_rx_time = rtc_now();           /* remember when this line arrived */
		rtc_have = 1;
}

void Copy_Alarm_DATA(uint8* tempData)
{
//		strcpy((char*)Get_Response_ALARM, tempData);
}



/* ============================================================
 * GET /get_rtc_time
 * Returns complete RTC data: current time + date + all alarms.
 * JSON keys are all uppercase.
 * ============================================================ */
int32 get_rtc_time(struct http_request_s *pReq)
{
    uint8  n;
    uint32 age;

    start_pdu_status = 0;
    start_rtc_data  = 1;

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");

    /* last good line, with  ,"AGE":n  added before the closing brace.
       Nothing received yet -> empty body (the page ignores it).
       The buffer is NOT wiped any more: AGE tells the page how old it is. */
    n = (uint8)strlen((char *)Get_Response_RTC);
    while (n > 0 && (Get_Response_RTC[n - 1] == '\r' || Get_Response_RTC[n - 1] == '\n')) n--;
    if (rtc_have && n > 0 && Get_Response_RTC[n - 1] == '}')
    {
        age = rtc_now() - rtc_rx_time;           /* seconds since the line arrived */
        if (age > 255) age = 255;
        Get_Response_RTC[n - 1] = '\0';
        WEB_PRINTF(pReq, "%s,\"AGE\":%d}", Get_Response_RTC, (uint16)age);
        Get_Response_RTC[n - 1] = '}';          /* restore */
    }
    WEB_END(pReq);
    return SUCCESS;
}



/* ============================================================
 * GET /get_alarms
 * Returns all 3 alarm times only (JSON, uppercase keys).
 * ============================================================ */
int32 get_alarms(struct http_request_s *pReq)
{
		start_alarm_data = 1;
		//printf("GET_ALARMS\r\n");
    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");
		//strcpy(Get_Response_ALARM, "{\"A1H\":2,\"A1M\":45,\"A2H\":4,\"A2M\":24,\"A3H\":6,\"A3M\":36}");
//    WEB_PRINTF(pReq,"%s", Get_Response_ALARM);

    WEB_END(pReq);
    return SUCCESS;
}

/* ================================================================== *
 *  parse_query_uint
 *
 *  Extract an integer query parameter from the raw request buffer.
 *
 *  The firmware stores the full HTTP request in pReq->pPath, e.g.:
 *
 *    "GET /set_rtc_time?H=12&M=12&S=12&D=12&MO=12&Y=2012 HTTP/1.1\r\n"
 *    "Host: 192.168.1.1\r\n"
 *    "Referer: http://192.168.1.1/vlan.cgi?page=set_rtc_data_alarm\r\n"
 *    ...
 *
 *  So we must:
 *    - start scanning right after the '?' in the request line
 *    - stop at the first ' ', '\r' or '\n' (end of request line)
 *    - never scan the headers (a '?' in Referer must not confuse us)
 *
 *  Exact-length key match, so "M" never matches "MO".
 *  Returns 0 on success, -1 if not found or malformed.
 * ================================================================== */
static int parse_query_uint(struct http_request_s *pReq,
                            const char *name,
                            int        *out)
{
    const char *p;
    const char *qs_end;
    size_t      nlen;

    if (!pReq || !pReq->pPath || !name || !out) return -1;

    nlen = strlen(name);
    if (nlen == 0) return -1;

    p = (const char *)pReq->pPath;

    /* advance to the first '?' = start of the query string */
    while (*p && *p != '?' && *p != ' ' && *p != '\r' && *p != '\n')
        p++;
    if (*p != '?') return -1;
    p++;                                   /* skip '?' */

    /* end of the request line: anything past this is headers */
    qs_end = p;
    while (*qs_end && *qs_end != ' ' && *qs_end != '\r' && *qs_end != '\n')
        qs_end++;

    /* scan "key=value&key=value..." inside [p, qs_end) */
    while (p < qs_end) {
        const char *kstart = p;
        const char *kend;
        size_t      klen;
        long        val    = 0;
        int         sign   = 1;
        int         digits = 0;

        /* key runs until '=' or '&' or end of query string */
        while (p < qs_end && *p != '=' && *p != '&')
            p++;
        kend = p;
        klen = (size_t)(kend - kstart);

        if (p >= qs_end || *p != '=') {
            /* key with no '=': skip to next '&' */
            while (p < qs_end && *p != '&') p++;
            if (p < qs_end && *p == '&') p++;
            continue;
        }
        p++;                               /* skip '=' */

        if (klen == nlen && memcmp(kstart, name, nlen) == 0) {
            /* matched: parse the value */
            if (p < qs_end && *p == '-')      { sign = -1; p++; }
            else if (p < qs_end && *p == '+') { p++; }

            while (p < qs_end && *p >= '0' && *p <= '9') {
                val = val * 10 + (*p - '0');
                p++;
                digits++;
            }

            /* value must end at '&' or end of query string */
            if (p != qs_end && *p != '&')
                return -1;
            if (digits == 0)
                return -1;

            *out = (int)(sign * val);
            return 0;
        }

        /* wrong key: skip to next '&' */
        while (p < qs_end && *p != '&') p++;
        if (p < qs_end && *p == '&') p++;
    }

    return -1;
}


/* ================================================================== *
 *  set_rtc_time_handler
 * ================================================================== */
int32 set_rtc_time_handler(struct http_request_s *pReq)
{
    int H = -1, M = -1, S = -1, D = -1, MO = -1, Y = -1;
    int ok = 0;

    if (parse_query_uint(pReq, "H",  &H)  != 0) H  = -1;
    if (parse_query_uint(pReq, "M",  &M)  != 0) M  = -1;
    if (parse_query_uint(pReq, "S",  &S)  != 0) S  = -1;
    if (parse_query_uint(pReq, "D",  &D)  != 0) D  = -1;
    if (parse_query_uint(pReq, "MO", &MO) != 0) MO = -1;
    if (parse_query_uint(pReq, "Y",  &Y)  != 0) Y  = -1;

    printf("RTC set: %02d:%02d:%02d  %02d-%02d-%04d\r\n", H, M, S, D, MO, Y);

    if (H  >= 0   && H  <= 23 &&
        M  >= 0   && M  <= 59 &&
        S  >= 0   && S  <= 59 &&
        D  >= 1   && D  <= 31 &&
        MO >= 1   && MO <= 12 &&
        Y  >= 2000 && Y <= 2099)
    {
        /* TODO: rtc_set_time(H, M, S); rtc_set_date(D, MO, Y); */
        ok = 1;
    }

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");

    if (ok)
        WEB_PRINTF(pReq, "{\"STATUS\":\"OK\"}");
    else
        WEB_PRINTF(pReq, "{\"STATUS\":\"ERR\"}");

    WEB_END(pReq);
    return SUCCESS;
}



int32 set_alarm_handler(struct http_request_s *pReq, int alarm_idx)
{
    int H = -1, M = -1, OUT = -1, ACT = -1;
    int ok = 0;

    /* Extract variables safely using our direct query string parser */
    if (parse_query_uint(pReq, "h",  &H)   != 0) H   = -1;
    if (parse_query_uint(pReq, "m",  &M)   != 0) M   = -1;
    if (parse_query_uint(pReq, "out", &OUT) != 0) OUT = -1;
    if (parse_query_uint(pReq, "act", &ACT) != 0) ACT = -1;

    /* Validate ranges */
    if (alarm_idx >= 1 && alarm_idx <= 8 &&
        H   >= 0 && H   <= 23 &&
        M   >= 0 && M   <= 59 &&
        OUT >= 1 && OUT <= 8  &&
        ACT >= 0 && ACT <= 1)
    {
        /* TODO: rtc_set_alarm(alarm_idx, H, M, OUT, ACT); */
        
			uart_cmd_arm(2);   /* keep GET_STATUS off the UART while this line goes out */
			rtc_cache_invalidate();   /* old schedule data must not be shown any more */
			printf("A:%d H:%02d M:%02d O:%d S:%d\r\n",alarm_idx,H,M,OUT,ACT);
        ok = 1;
    }
    else
    {
        printf("ALARM %d FAILED: H=%d M=%d OUT=%d ACT=%d\r\n", 
               alarm_idx, H, M, OUT, ACT);
    }

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");

    if (ok)
        WEB_PRINTF(pReq,
            "{\"STATUS\":\"OK\",\"ALARM\":%d,\"H\":%d,\"M\":%d,\"OUT\":%d,\"ACT\":%d}",
            alarm_idx, H, M, OUT, ACT);
    else
        WEB_PRINTF(pReq,
            "{\"STATUS\":\"ERR\",\"ALARM\":%d}", alarm_idx);

    WEB_END(pReq);
    return SUCCESS;
}


/* ================================================================== *
 *  OPTIONAL threshold handlers (the page does not use them: it prints the
 *  flash values itself and stores through /set_pdu_name?port&min&max).
 *  Only needed if html_api.c already has routes for them; otherwise the
 *  linker just reports them as uncalled (harmless warning).
 *
 *  GET /get_pdu_thr                      -> {"M":mask,"MIN":[x8],"MAX":[x8]}
 *  GET /set_pdu_thr?port=n&min=x&max=y   -> OK / ERR
 * ================================================================== */
int32 get_pdu_thr(struct http_request_s *pReq)
{
    uint8  i;
    uint16 cm, cx;
    uint8  mask = 0;

    for (i = 1; i <= PDU_NUM_PORTS; i++)
    {
        if (sal_flash_pdu_thr_get(i, &cm, &cx) == SAL_ERR_SUCCESS) mask |= (uint8)(1 << (i - 1));
    }

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: application/json");
    WEB_HEADER(pReq, "Cache-Control: no-cache");
    WEB_PRINTF(pReq, "{\"M\":%d,\"MIN\":[", (uint16)mask);
    for (i = 1; i <= PDU_NUM_PORTS; i++)
    {
        if (i > 1) WEB_PUTS(pReq, ",");
        if (sal_flash_pdu_thr_get(i, &cm, &cx) != SAL_ERR_SUCCESS) cm = 0;
        WEB_PRINTF(pReq, "%d", (uint16)cm);
    }
    WEB_PUTS(pReq, "],\"MAX\":[");
    for (i = 1; i <= PDU_NUM_PORTS; i++)
    {
        if (i > 1) WEB_PUTS(pReq, ",");
        if (sal_flash_pdu_thr_get(i, &cm, &cx) != SAL_ERR_SUCCESS) cx = 0;
        WEB_PRINTF(pReq, "%d", (uint16)cx);
    }
    WEB_PUTS(pReq, "]}");
    WEB_END(pReq);
    return SUCCESS;
}

int32 set_pdu_thr(struct http_request_s *pReq)
{
    int port = -1, mn = -1, mx = -1;

    if (parse_query_uint(pReq, "port", &port) != 0) port = -1;
    if (parse_query_uint(pReq, "min",  &mn)   != 0) mn   = -1;
    if (parse_query_uint(pReq, "max",  &mx)   != 0) mx   = -1;

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: text/plain");
    WEB_HEADER(pReq, "Cache-Control: no-cache");
    WEB_PUTS(pReq, pdu_thr_store(port, mn, mx) ? "OK" : "ERR");
    WEB_END(pReq);
    return SUCCESS;
}