#pragma STRING(far)
/*
 * Copyright(c) Realtek Semiconductor Corporation, 2009
 * All rights reserved.
 *
 * $Revision$
 * $Date$
 *
 * Purpose : The handler of HTTP request to QoS function
 *
 * Feature : Response the request related to QoS function
 *
 */

/*
 * Include Files
 */
#include <stdio.h>
#include <stdlib.h>

#include <ctype.h>
#include <salqos.h>
#include <salerror.h>
#include <saltrunk.h>
#include <salsys.h>

#include <web/web_api.h>
#include "web_qos.h"
#include "web_util.h"
/*
 * Symbol Definition
 */
/*
 * Data Declaration
 */
    
/*
 * Function Declaration
 */

/*
 * Function: get_qos
 * -----------------
 * Placeholder handler for QoS main page.
 * Currently displays simple text response.
 * Can be extended for main QoS configuration.
 */
int32 get_qos(struct http_request_s *pReq)
{
    WEB_BEGIN(pReq);

    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: text/html");

    WEB_PRINTF(pReq, "<html>\n");
    WEB_PRINTF(pReq, "This is qos.cgi");
    WEB_PRINTF(pReq, "</html>\n");

    WEB_END(pReq);

    return SUCCESS;
}

/*
 * Function: get_qos_portbasedpriority
 * -----------------------------------
 * Displays port-based priority configuration page.
 * Currently placeholder - returns empty HTML.
 * Intended to show port-to-priority mapping settings.
 */
int32 get_qos_portbasedpriority(struct http_request_s *pReq)
{
    //    sal_qos_pri2queue_t pri2qid;
    sal_pri_t pri;
    uint8 port = 0;
    uint8 logicPortStr[MAX_LOGIC_ID_LEN];
    //    uint8       i;
    uint8 queue_num;

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: text/html");

    WEB_PRINTF(pReq, "<html>\n");
    WEB_PRINTF(pReq, "</html>\n");
    WEB_END(pReq);

    return SUCCESS;
}

/*
 * Function: get_qos_packetscheduling
 * ----------------------------------
 * Displays packet scheduling configuration page.
 * Shows queue weights and scheduling algorithm settings.
 * Currently placeholder - returns empty HTML.
 */
int32 get_qos_packetscheduling(struct http_request_s *pReq)
{
    sal_qos_queue_weights_t qweights;
    uint8 port = 0;
    uint8 queue_num;
    uint8 i;

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: text/html");

    WEB_PRINTF(pReq, "<html>\n");
    
    WEB_PRINTF(pReq, "</html>\n");

    WEB_END(pReq);

    return SUCCESS;
}

/*
 * Function: get_qos_internalPriority
 * ----------------------------------
 * Displays internal priority selection configuration page.
 * Shows priority decision order for QoS classification.
 * Currently placeholder - returns empty HTML.
 */
int32 get_qos_internalPriority(struct http_request_s *pReq)
{
    uint16 int_pri_number;
    sal_qos_pri_selet_t int_pri;

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: text/html");

    WEB_PRINTF(pReq, "<html>\n");
    
    WEB_PRINTF(pReq, "</html>\n");
    WEB_END(pReq);

    return SUCCESS;
}

/*
 * Function: get_qos_dscpremapping
 * -------------------------------
 * Displays DSCP priority remapping configuration page.
 * Shows DSCP-to-internal-priority mapping table.
 * Currently placeholder - returns empty HTML.
 */
int32 get_qos_dscpremapping(struct http_request_s *pReq)
{
    uint16 dscp;
    uint8 queue_num, pri;
    sal_dscp_t dscp_val;
    sal_pri_t int_pri;

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: text/html");

    WEB_PRINTF(pReq, "<html>\n");

    WEB_PRINTF(pReq, "</html>\n");
    WEB_END(pReq);

    return SUCCESS;
}

/*
 * Function: get_qos_pri2queueid
 * -----------------------------
 * Displays priority-to-queue mapping configuration page.
 * Shows mapping of internal priorities to queue IDs.
 * Currently placeholder - returns empty HTML.
 */
int32 get_qos_pri2queueid(struct http_request_s *pReq)
{
    uint16 pri;
    uint8 queue_num, que;
    sal_qos_pri2queue_t priToQueueMap;

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: text/html");

    WEB_PRINTF(pReq, "<html>\n");
    WEB_PRINTF(pReq, "</html>\n");
    WEB_END(pReq);

    return SUCCESS;
}

/*
 * Function: post_qos_portbasedpriority
 * ------------------------------------
 * Processes port-based priority form submission.
 * Extracts selected ports and priority value from POST data.
 * Applies priority setting to selected ports via sal_qos_portPri_set().
 * Refreshes port-based priority page after applying.
 */
int32 post_qos_portbasedpriority(struct http_request_s *pReq)
{
    int32 ret;
    int16 i;
    uint8 port[SAL_MAX_LOGIC_COMBO_PORT];
    uint8 *pValue;
    uint8 settingCnt = 0, priority = 0;

    WEB_VAR(pReq, "portid", &pValue);
    if (pValue)
    {
        port[settingCnt++] = atoi(pValue);
    }
    while (pValue != NULL)
    {
        WEB_VAR(pReq, NULL, &pValue);
        if (pValue)
        {
            port[settingCnt++] = atoi(pValue);
        }
    }

    WEB_VAR(pReq, "port_priority", &pValue);
    if (pValue)
    {
        priority = atoi(pValue);
    }

    for (i = 0; i < settingCnt; ++i)
    {

        if (!(sal_trunk_logicId_exist(port[i])))
        {
            continue;
        }
#if 1

        if ((ret = sal_qos_portPri_set(port[i], priority)) != SAL_ERR_SUCCESS)
            return ret;
#else
        if ((ret = sal_qos_port2queue_set(port[i], qid)) != SAL_ERR_SUCCESS)
        {
            printerr(pReq, ret);
            return SUCCESS;
        }
#endif
    }

    get_qos_portbasedpriority(pReq);
    return SUCCESS;
}

/*
 * Function: post_qos_queueweight
 * ------------------------------
 * Processes queue weight configuration form submission.
 * Extracts queue IDs and weight value from POST data.
 * Updates WRR weights for selected queues on all ports.
 * Refreshes packet scheduling page after applying.
 */
int32 post_qos_queueweight(struct http_request_s *pReq)
{
    sal_qos_queue_weights_t qweights;
    int32 ret;
    int16 i;
    uint8 port;
    uint8 queueId[SAL_MAX_NUM_OF_QUEUE];
    uint8 *value;

    uint8 entryNum, weight;

    entryNum = 0;
    weight = 0;
    WEB_VAR(pReq, "queueid", &value);
    if (value)
    {
        queueId[entryNum++] = atoi(value);
    }
    while (value != NULL)
    {
        WEB_VAR(pReq, NULL, &value);
        if (value)
        {
            queueId[entryNum++] = atoi(value);
        }
    }

    WEB_VAR(pReq, "weight", &value);
    if (value)
    {
        weight = atoi(value);
    }

    for (port = 0; port < SAL_PORT_ID_CPU; ++port)
    {

        if (!(sal_trunk_logicId_exist(port)))
        {
            continue;
        }

        sal_qos_schedulingQueue_get(port, &qweights);
        for (i = 0; i < entryNum; i++)
        {
            qweights.weights[queueId[i]] = weight;
        }
        if ((ret = sal_qos_schedulingQueue_set(port, &qweights)) != SAL_ERR_SUCCESS)
        {
            printerr(pReq, ret);
            return SUCCESS;
        }
    }

    get_qos_packetscheduling(pReq);
    return SUCCESS;
}

/*
 * Function: post_qos_internalPriority
 * -----------------------------------
 * Processes internal priority selection form submission.
 * Extracts priority source selections and decision value.
 * Updates priority order for selected sources (port, dot1q, ACL, DSCP, etc.).
 * Refreshes internal priority page after applying.
 */
int32 post_qos_internalPriority(struct http_request_s *pReq)
{
    int32 ret;
    int16 i;
    uint16 priSet[8];
    uint8 *pValue;
    uint8 settingCnt = 0;
    uint16 dec;
    sal_qos_pri_selet_t priDec;

    WEB_VAR(pReq, "internalPriority", &pValue);
    if (pValue)
    {
        priSet[settingCnt++] = atoi(pValue);
    }
    while (pValue != NULL)
    {
        WEB_VAR(pReq, NULL, &pValue);
        if (pValue)
        {
            priSet[settingCnt++] = atoi(pValue);
        }
    }

    WEB_VAR(pReq, "decision", &pValue);
    if (pValue)
    {
        dec = atoi(pValue);
    }

    sal_qos_priSel_get(&priDec);
    for (i = 0; i < settingCnt; i++)
    {
        if (priSet[i] == 0)
        {
            priDec.port_pri = (uint32)dec;
        }
        else if (priSet[i] == 1)
        {
            priDec.dot1q_pri = (uint32)dec;
        }
        else if (priSet[i] == 2)
        {
            priDec.acl_pri = (uint32)dec;
        }
        else if (priSet[i] == 3)
        {
            priDec.dscp_pri = (uint32)dec;
        }
        else if (priSet[i] == 4)
        {
            priDec.cvlan_pri = dec;
        }
        else if (priSet[i] == 5)
        {
            priDec.svlan_pri = (uint32)dec;
        }
        else if (priSet[i] == 6)
        {
            priDec.dmac_pri = (uint32)dec;
        }
        else if (priSet[i] == 7)
        {
            priDec.smac_pri = (uint32)dec;
        }
        else
        {
            get_qos_internalPriority(pReq);
            return SUCCESS;
        }
    }

    if ((ret = sal_qos_priSel_set(&priDec)) != SAL_ERR_SUCCESS)
    {
        printerr(pReq, ret);
        return SUCCESS;
    }
    get_qos_internalPriority(pReq);
    return SUCCESS;
}

/*
 * Function: post_qos_dscpremapping
 * --------------------------------
 * Processes DSCP priority remapping form submission.
 * Extracts DSCP values and priority to map.
 * Updates DSCP-to-internal-priority mapping for selected DSCP values.
 * Refreshes DSCP remapping page after applying.
 */
int32 post_qos_dscpremapping(struct http_request_s *pReq)
{
    int32 ret;
    int16 i;
    uint32 j;
    uint32 dscp[SAL_MAX_VALUE_OF_DSCP];
    uint8 priValue;
    uint8 settingCnt = 0, qid = 0;
    uint8 *pValue;

    WEB_VAR(pReq, "dscp_value", &pValue);
    if (pValue)
    {
        dscp[settingCnt++] = atoi(pValue);
    }
    while (pValue != NULL)
    {
        WEB_VAR(pReq, NULL, &pValue);
        if (pValue)
        {
            dscp[settingCnt++] = atoi(pValue);
        }
    }

    WEB_VAR(pReq, "dscp_priority", &pValue);
    if (pValue)
    {
        priValue = atoi(pValue);
    }

    for (i = 0; i < settingCnt; ++i)
    {
        for (j = 0; j < SAL_MAX_VALUE_OF_DSCP; j++)
        {
            if (dscp[i] == j)
            {
                if ((ret = sal_qos_dscpPriRemap_set(j, priValue)) != SAL_ERR_SUCCESS)
                {
                    printerr(pReq, ret);
                    return SUCCESS;
                }
            }
        }
    }

    get_qos_dscpremapping(pReq);
    return SUCCESS;
}

/*
 * Function: post_qos_pri2queueid
 * ------------------------------
 * Processes priority-to-queue mapping form submission.
 * Extracts priority values and queue ID to map.
 * Updates priority-to-queue mapping table.
 * Refreshes priority-to-queue page after applying.
 */
int32 post_qos_pri2queueid(struct http_request_s *pReq)
{
    int32 ret;
    int16 i;
    uint8 j;
    uint16 priority[SAL_MAX_NUM_OF_PRIORITY], tmp;
    uint32 queueid;
    uint8 settingCnt = 0, qid = 0;
    uint8 *pValue;
    uint8 queue_num;
    sal_qos_pri2queue_t priToQue;

    WEB_VAR(pReq, "priority_value", &pValue);
    if (pValue)
    {
        tmp = atoi(pValue);
        priority[settingCnt++] = tmp;
    }
    while (pValue != NULL)
    {
        WEB_VAR(pReq, NULL, &pValue);
        if (pValue)
        {
            priority[settingCnt++] = atoi(pValue);
        }
    }

    WEB_VAR(pReq, "priority_to_queueid", &pValue);
    if (pValue)
    {
        queueid = atoi(pValue);
    }
    sal_qos_queueNum_get(0, &queue_num);
    sal_qos_priMap_get(queue_num, &priToQue);

    for (i = 0; i < settingCnt; ++i)
    {
        for (j = 0; j < SAL_MAX_NUM_OF_PRIORITY; j++)
        {
            if (j == priority[i])
            {
                priToQue.pri2queue[j] = queueid;
            }
        }
    }
    if ((ret = sal_qos_priMap_set(queue_num, &priToQue)) != SAL_ERR_SUCCESS)
    {
        printerr(pReq, ret);
        return SUCCESS;
    }

    get_qos_pri2queueid(pReq);
    return SUCCESS;
}



/* ==================================================================
 *  get_rtc : RTC time, date and the per-outlet ON / OFF schedules
 *
 *  Schedules are per outlet, independent ON and OFF, daily.
 *  GET_RTC line from MCU2:
 *     {"H":..,"M":..,"S":..,"D":..,"MO":..,"Y":..,"ON":[8],"OFF":[8]}
 *     value 0 = not set / cancelled, else 1 + HH*60 + MM
 *  Each schedule has its own Cancel button:
 *     /clear_alarm?out=N&act=1 (ON) | act=0 (OFF)
 * ================================================================== */
int32 get_rtc(struct http_request_s *pReq)
{
    int n;

    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: text/html");
    WEB_PUTS(pReq,
    "<html><head><meta name=viewport content=\"width=device-width,initial-scale=1\">"
    "<title>RTC INFO</title>"
    "<style>"
    "body{font-family:Arial,sans-serif;background:#f0f2f5;margin:0;min-height:100vh;display:flex;justify-content:center;align-items:center;padding:20px;box-sizing:border-box;color:#1c1f23}"
    ".container{background:#fff;border-radius:12px;padding:32px;width:100%;max-width:900px;box-shadow:0 4px 20px rgba(0,0,0,.1);}"
    "h1{font-size:20px;margin:0 0 24px;padding-bottom:12px;border-bottom:3px solid #0f1a2b;text-transform:uppercase;letter-spacing:1px;color:#1c1f23;}"
    "h2{font-size:14px;margin:24px 0 8px;text-transform:uppercase;letter-spacing:1px;color:#6b7280}"
    "table{width:100%;border-collapse:collapse;font-size:15px}"
    "th{text-align:left;padding:12px 10px;background:#f1f3f5;color:#6b7280;font-weight:600;font-size:12px;text-transform:uppercase;letter-spacing:.5px}"
    "td{padding:12px 10px;border-bottom:1px solid #e9ecef;text-transform:uppercase}"
    "td.cdc,th.cdc{text-align:right;font-weight:700;color:#0f1a2b}"
    "td.v{text-align:right;font-weight:700;font-size:17px;color:#0f1a2b}"
    "tr:last-child td{border:none}"
    "tr.nx td{background:#fff9db}"
    ".tag{display:inline-block;padding:3px 7px;border-radius:4px;font-size:11px;font-weight:700;margin-left:6px}"
    ".tag.on{background:#d3f9d8;color:#2b8a3e}"
    ".tag.off{background:#ffe3e3;color:#c92a2a}"
    ".tag.dis{background:#e9ecef;color:#6b7280;margin-left:0}"
    ".cx{margin-left:6px;padding:3px 8px;border:1px solid #c92a2a;border-radius:4px;background:#fff;color:#c92a2a;font-size:11px;font-weight:700;cursor:pointer;text-transform:uppercase}"
    ".cx:hover{background:#ffe3e3}"
    "</style></head><body>"
    "<div class=container>"
    "<h1>RTC Time, Date & Schedules</h1>"
    "<table>"
    "<tr><td>Current Time</td><td class=v id=t>--:--:--</td></tr>"
    "<tr><td>Current Date</td><td class=v id=d>--/--/----</td></tr>"
    "</table>"
    "<h2>Daily schedules (each outlet: own ON and own OFF)</h2>"
    "<table>"
    "<tr><th>Outlet</th><th>ON at</th><th class=cdc>ON in</th><th>OFF at</th><th class=cdc>OFF in</th></tr>");

    for (n = 1; n <= 8; n++)
    {
        WEB_PRINTF(pReq,
            "<tr id=r%d><td>Outlet %d</td><td id=a0_%d>--</td><td class=cdc id=c0_%d>--</td>"
            "<td id=a1_%d>--</td><td class=cdc id=c1_%d>--</td></tr>",
            n, n, n, n, n, n);
    }

    WEB_PUTS(pReq,
    "</table>"
    "</div>"
    "<script>"
    "const p2=n=>String(n).padStart(2,'0');"
    "let have=false,bS=0,bM=0,lastOk=0,sch=[null,null],hold={};"
    "function G(i){return document.getElementById(i)}"
    "function sodAt(ms){return (bS+Math.floor((ms-bM)/1000))%86400}"
    "function en(s,n){return !!(sch[s]&&sch[s][n-1]>0&&Date.now()>=(hold[s+'_'+n]||0))}"

    "function drawA(s,n){"
    "  let v=sch[s][n-1],x=v-1,c=G('a'+s+'_'+n),h;"
    "  if(en(s,n)){"
    "    h=p2(Math.floor(x/60))+':'+p2(x%60)+'<span class=\"tag '+(s?'off':'on')+'\">'+(s?'OFF':'ON')+'</span>'"
    "     +'<button class=cx onclick=cancelSched('+s+','+n+')>Cancel</button>';"
    "  }else h='<span class=\"tag dis\">NOT SET</span>';"
    "  c.innerHTML=h;"
    "}"

    "async function cancelSched(s,n){"
    "  if(!confirm('Cancel Outlet '+n+' '+(s?'OFF':'ON')+' schedule?'))return;"
    "  try{const r=await fetch('/clear_alarm?out='+n+'&act='+(s?0:1),{cache:'no-store'});if(!r.ok)throw 0}"
    "  catch(e){alert('Cancel failed. Try again.');return}"
    "  hold[s+'_'+n]=Date.now()+8000;drawA(s,n);updateUI();"
    "}"

    "function updateUI(){"
    "  if(!have)return;"
    "  let s=sodAt(Date.now()),h=Math.floor(s/3600),m=Math.floor(s%3600/60),bd=-1,bn=0;"
    "  G('t').textContent=p2(h)+':'+p2(m)+':'+p2(s%60);"
    "  G('t').style.opacity=(Date.now()-lastOk>20000)?0.4:1;"
    "  for(let n=1;n<=8;n++)G('r'+n).className='';"
    "  for(let k=0;k<2;k++)for(let n=1;n<=8;n++){"
    "    let c=G('c'+k+'_'+n);"
    "    if(!en(k,n)){c.textContent='--';c.style.color='';continue}"
    "    let df=sch[k][n-1]-1-(h*60+m);"
    "    if(df<0)df+=1440;"
    "    c.textContent=p2(Math.floor(df/60))+'H '+p2(df%60)+'M';"
    "    c.style.color=(df<60)?'#e8590c':'';"
    "    if(bd<0||df<bd){bd=df;bn=n}"
    "  }"
    "  if(bn)G('r'+bn).className='nx';"
    "}"

    "function okArr(a){if(!Array.isArray(a)||a.length!=8)return false;for(let i=0;i<8;i++)if(!(a[i]>=0&&a[i]<=1440))return false;return true}"

    "async function fetchAll(){"
    "  let wait=1000;"
    "  try{"
    "    const t0=Date.now(),r=await fetch('/get_rtc_time',{cache:'no-store'}),t1=Date.now();"
    "    if(!r.ok)throw 0;"
    "    const j=await r.json();"
    "    if(j.H===undefined||j.S===undefined||!okArr(j.ON)||!okArr(j.OFF))throw 0;"
    "    if(j.H>23||j.M>59||j.S>59||j.D<1||j.D>31||j.MO<1||j.MO>12)throw 0;"
    "    let age=(j.AGE===undefined)?0:j.AGE;"
    "    if(age>15)throw 0;"
    "let mid=(t0+t1)/2,"
    "target=(j.H*3600+j.M*60+j.S+age)%86400;"
"if(!have){bS=target;bM=mid;have=true;}"
    "    lastOk=Date.now();"
    "    G('d').textContent=p2(j.D)+'/'+p2(j.MO)+'/'+j.Y;"
    "    sch=[j.ON,j.OFF];"
    "    for(let k=0;k<2;k++)for(let n=1;n<=8;n++)drawA(k,n);"
    "    updateUI();"
    "    wait=5000;"
    "  }catch(e){}"
    "  setTimeout(fetchAll,wait);"
    "}"
    "fetchAll();"
    "setInterval(updateUI,1000);"
    "</script></body></html>");
    WEB_END(pReq);
    return SUCCESS;
}





int32 set_rtc_time_date(struct http_request_s *pReq)
{
    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: text/html");

    WEB_PRINTF(pReq, "<html><head><meta name=viewport content=\"width=device-width,initial-scale=1\">");
    WEB_PRINTF(pReq, "<title>Set RTC Time & Date</title>");
    
    WEB_PRINTF(pReq, "<style>");
    WEB_PRINTF(pReq, "body{font-family:Arial,sans-serif;background:#f0f2f5;margin:0;min-height:100vh;display:flex;justify-content:center;align-items:center;padding:20px;box-sizing:border-box;}");
    
    /* Container styled identically to the Alarm page */
    WEB_PRINTF(pReq, ".container{background:#fff;border-radius:12px;padding:32px;width:100%%;max-width:480px;box-shadow:0 4px 20px rgba(0,0,0,.1);}");
    WEB_PRINTF(pReq, "h1{font-size:20px;margin:0 0 24px;padding-bottom:12px;border-bottom:3px solid #0f1a2b;text-transform:uppercase;letter-spacing:1px;color:#1c1f23;}");
    
    WEB_PRINTF(pReq, ".box{border:1px solid #e5e7eb;border-radius:8px;padding:24px;}");
    WEB_PRINTF(pReq, "label{display:block;font-size:12px;font-weight:600;color:#6b7280;margin:12px 0 6px;}");
    
    WEB_PRINTF(pReq, "input{width:100%%;padding:12px;border:1px solid #d1d5db;border-radius:6px;font-size:14px;box-sizing:border-box;outline:none;}");
    WEB_PRINTF(pReq, "input:focus{border-color:#00d4ff;box-shadow:0 0 0 2px rgba(0,212,255,0.2);}");
    
    /* Changed button to Blue/Teal theme */
    WEB_PRINTF(pReq, "button{width:100%%;margin-top:24px;padding:14px;background:#0f1a2b;color:#fff;border:0;border-radius:6px;font-size:15px;font-weight:700;cursor:pointer;transition:background 0.2s;}");
    WEB_PRINTF(pReq, "button:hover{background:#1a2f44;}");
    
    WEB_PRINTF(pReq, ".msg{margin-top:16px;font-size:14px;font-weight:600;text-align:center;min-height:20px;}");
    WEB_PRINTF(pReq, "</style></head><body>");

    WEB_PRINTF(pReq, "<div class=container><h1>Set RTC Time & Date</h1><div class=box>");

    WEB_PRINTF(pReq, "<label>Hour (0-23)</label><input id=h type=number min=0 max=23 value=0>");
    WEB_PRINTF(pReq, "<label>Minute (0-59)</label><input id=mi type=number min=0 max=59 value=0>");
    WEB_PRINTF(pReq, "<label>Second (0-59)</label><input id=s type=number min=0 max=59 value=0>");
    WEB_PRINTF(pReq, "<label>Day (1-31)</label><input id=d type=number min=1 max=31 value=1>");
    WEB_PRINTF(pReq, "<label>Month (1-12)</label><input id=mo type=number min=1 max=12 value=1>");
    WEB_PRINTF(pReq, "<label>Year</label><input id=y type=number min=2020 max=2099 value=2026>");
    
    WEB_PRINTF(pReq, "<button type=button onclick=\"f()\">Apply Time & Date</button>");
    WEB_PRINTF(pReq, "<div class=msg id=m></div>");

    WEB_PRINTF(pReq, "</div></div><script>");

    WEB_PRINTF(pReq, "async function f(){");
    WEB_PRINTF(pReq, "var m=document.getElementById('m');");
    WEB_PRINTF(pReq, "var h=document.getElementById('h').value;");
    WEB_PRINTF(pReq, "var mi=document.getElementById('mi').value;");
    WEB_PRINTF(pReq, "var s=document.getElementById('s').value;");
    WEB_PRINTF(pReq, "var d=document.getElementById('d').value;");
    WEB_PRINTF(pReq, "var mo=document.getElementById('mo').value;");
    WEB_PRINTF(pReq, "var y=document.getElementById('y').value;");
    
    WEB_PRINTF(pReq, "var u='/set_rtc_time?H='+h+'&M='+mi+'&S='+s+'&D='+d+'&MO='+mo+'&Y='+y;");
    
    WEB_PRINTF(pReq, "try{");
    WEB_PRINTF(pReq, "const r=await fetch(u,{cache:'no-store'});");
    WEB_PRINTF(pReq, "m.textContent=r.ok?'Time & Date Updated':'Failed ('+r.status+')';");
    WEB_PRINTF(pReq, "m.style.color=r.ok?'#0f1a2b':'#e03131';");
    WEB_PRINTF(pReq, "}catch(e){m.textContent='Error: '+e;m.style.color='#e03131';}");
    WEB_PRINTF(pReq, "}");
    
    WEB_PRINTF(pReq, "</script></body></html>");

    WEB_END(pReq);
    return SUCCESS;
}


/* ==================================================================
 *  set_rtc_alarm : set / cancel ONE schedule (outlet + ON or OFF)
 *  - picks up the stored time of the chosen outlet/action
 *  - warns if the same outlet already has the OPPOSITE action in the
 *    same minute (MCU2 then runs only OFF)
 *  - daily repeat only
 * ================================================================== */
int32 set_rtc_alarm(struct http_request_s *pReq)
{
    WEB_BEGIN(pReq);
    WEB_STATUS(pReq, HTTP_STATUS_OK);
    WEB_HEADER(pReq, "Content-Type: text/html");

    WEB_PUTS(pReq, "<html><head><meta name=viewport content=\"width=device-width,initial-scale=1\">"
        "<title>Set RTC Schedules</title><style>"
        "body{font-family:Arial,sans-serif;background:#f0f2f5;margin:0;min-height:100vh;display:flex;justify-content:center;align-items:center;padding:20px;box-sizing:border-box;}"
        ".container{background:#fff;border-radius:12px;padding:32px;width:100%;max-width:480px;box-shadow:0 4px 20px rgba(0,0,0,.1);}"
        "h1{font-size:20px;margin:0 0 24px;padding-bottom:12px;border-bottom:3px solid #0f1a2b;text-transform:uppercase;letter-spacing:1px;color:#1c1f23;}"
        ".box{border:1px solid #e5e7eb;border-radius:8px;padding:24px;}"
        "label{display:block;font-size:12px;font-weight:600;color:#6b7280;margin:12px 0 6px;}"
        "input,select{width:100%;padding:12px;border:1px solid #d1d5db;border-radius:6px;font-size:14px;box-sizing:border-box;outline:none;}"
        "input:focus,select:focus{border-color:#00d4ff;box-shadow:0 0 0 2px rgba(0,212,255,0.2);}"
        "button{width:100%;margin-top:24px;padding:14px;background:#0f1a2b;color:#fff;border:0;border-radius:6px;font-size:15px;font-weight:700;cursor:pointer;transition:background 0.2s;}"
        "button:hover{background:#1a2f44;}"
        ".cancel{background:#fff;color:#c92a2a;border:1px solid #c92a2a;margin-top:10px}.cancel:hover{background:#ffe3e3}"
        ".info{margin-top:10px;font-size:12px;color:#6b7280;min-height:16px}"
        ".msg{margin-top:16px;font-size:14px;font-weight:600;text-align:center;min-height:20px;}"
        "</style></head><body>"
        "<div class=container><h1>Set RTC Schedule</h1><div class=box>");

    WEB_PUTS(pReq,
        "<label>Outlet</label><select id=out onchange=\"prefill()\">"
        "<option value=1>Outlet 1</option><option value=2>Outlet 2</option>"
        "<option value=3>Outlet 3</option><option value=4>Outlet 4</option>"
        "<option value=5>Outlet 5</option><option value=6>Outlet 6</option>"
        "<option value=7>Outlet 7</option><option value=8>Outlet 8</option>"
        "</select>"
        "<label>Action (ON and OFF are separate schedules)</label><select id=act onchange=\"prefill()\">"
        "<option value=1>ON</option><option value=0>OFF</option></select>"
        "<div class=info id=info>Reading current schedules...</div>"
        "<label>Hour (0-23)</label><input id=h type=number min=0 max=23 value=0>"
        "<label>Minute (0-59)</label><input id=m type=number min=0 max=59 value=0>"
        "<label>Repeat</label><input value=\"Every day\" disabled>"
        "<button type=button onclick=\"sendAlarm()\">Apply Schedule</button>"
        "<button type=button class=cancel onclick=\"cancelAlarm()\">Cancel This Schedule</button>"
        "<div class=msg id=msg></div>"
        "</div></div><script>");

    WEB_PUTS(pReq,
        "var cur=null,tries=0;"
        "function G(i){return document.getElementById(i)}"
        "function p2(n){return (n<10?'0':'')+n}"
        "function ci(v,lo,hi){var n=parseInt(String(v).replace(/[^0-9]/g,''),10);return (isFinite(n)&&n>=lo&&n<=hi)?n:null}"
        "function slotVal(o,a){if(!cur)return 0;var r=a?cur.ON:cur.OFF;return r[o-1]||0}"
        "function setVal(o,a,v){if(!cur)return;var r=a?cur.ON:cur.OFF;r[o-1]=v}"

        "function prefill(){"
        "var o=ci(G('out').value,1,8),a=ci(G('act').value,0,1),v,x,hh,mm,i=G('info');"
        "if(o===null||a===null)return;"
        "if(!cur){i.textContent='Reading current schedules...';return}"
        "v=slotVal(o,a);"
        "if(v>0){x=v-1;hh=Math.floor(x/60);mm=x-hh*60;G('h').value=hh;G('m').value=mm;"
        "i.textContent='Current: '+p2(hh)+':'+p2(mm)+' every day'}"
        "else i.textContent='Not set'}"

        "function load(){"
        "var x=new XMLHttpRequest();x.open('GET','/get_rtc_time',true);"
        "x.onreadystatechange=function(){if(x.readyState==4){var j=null;"
        "try{j=JSON.parse(x.responseText)}catch(e){}"
        "if(j&&j.ON&&j.OFF&&j.ON.length==8&&j.OFF.length==8){cur=j;prefill()}"
        "else if(++tries<8)setTimeout(load,1500)}};x.send()}"
        "load();");

    WEB_PUTS(pReq,
        "function sendAlarm(){"
        "var msg=G('msg'),out=ci(G('out').value,1,8),act=ci(G('act').value,0,1),"
        "h=ci(G('h').value,0,23),m=ci(G('m').value,0,59),pv,clash=false;"
        "if(out===null||act===null||h===null||m===null){"
        "msg.textContent='Invalid input';msg.style.color='#e03131';return}"
        /* clash check: opposite action of the SAME outlet at the same minute */
        "pv=slotVal(out,act?0:1);"
        "if(pv>0&&pv-1===h*60+m){clash=true;"
        "if(!confirm('Warning: Outlet '+out+' already has an '+(act?'OFF':'ON')+' schedule at '+p2(h)+':'+p2(m)+'.\\nIf both fall in the same minute only OFF will run.\\nSave anyway?'))return}"
        "var xhr=new XMLHttpRequest();"
        "xhr.open('GET','/set_alarm1?h='+h+'&m='+m+'&out='+out+'&act='+act,true);"
        "xhr.onreadystatechange=function(){if(xhr.readyState==4){"
        "if(xhr.status==200){var j=null;try{j=JSON.parse(xhr.responseText)}catch(e){}"
        "if(j&&(j.status==='ok'||j.STATUS==='OK')){"
        "setVal(out,act,1+h*60+m);prefill();"
        "msg.textContent='Outlet '+out+' '+(act?'ON':'OFF')+' every day at '+p2(h)+':'+p2(m)+(clash?'  (same minute as the other action: OFF wins)':'');"
        "msg.style.color=clash?'#e8590c':'#0f1a2b'}"
        "else{msg.textContent='Failed';msg.style.color='#e03131'}}"
        "else{msg.textContent='Error: '+xhr.status;msg.style.color='#e03131'}}};"
        "xhr.send()}"

        "function cancelAlarm(){"
        "var msg=G('msg'),out=ci(G('out').value,1,8),act=ci(G('act').value,0,1);"
        "if(out===null||act===null)return;"
        "if(!confirm('Cancel Outlet '+out+' '+(act?'ON':'OFF')+' schedule?'))return;"
        "var x=new XMLHttpRequest();x.open('GET','/clear_alarm?out='+out+'&act='+act,true);"
        "x.onreadystatechange=function(){if(x.readyState==4){"
        "if(x.status==200){setVal(out,act,0);prefill();msg.textContent='Outlet '+out+' '+(act?'ON':'OFF')+' schedule cancelled';msg.style.color='#0f1a2b'}"
        "else{msg.textContent='Error: '+x.status;msg.style.color='#e03131'}}};x.send()}"
        "</script></body></html>");

    WEB_END(pReq);
    return SUCCESS;
}