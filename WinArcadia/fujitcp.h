#ifndef FUJITCP_H
#define FUJITCP_H

#include "fujibus.h"

int fujitcp_init(const char *hostport);
void fujitcp_close(void);
void fujitcp_abort(void);
bool fujitcp_active(void);
void fujitcp_set_idle(void (*hook)(void));

fb_status_t fujitcp_transact(
    uint8_t device,
    uint8_t command,
    const fb_param_t *params,
    unsigned nparams,
    const uint8_t *payload,
    uint16_t payload_len,
    uint32_t timeout_ms,
    fb_reply_t *reply
);

void fujitcp_send_bare(
    uint8_t device,
    uint8_t command,
    const uint8_t *payload,
    uint16_t payload_len
);

#endif
