#include "parser.h"
#include <regex.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

/* ── regex helpers ──────────────────────────────────────────────────── */

static bool regex_match(const char *pat, const char *str,
                        int nm, regmatch_t *m)
{
    regex_t re;
    if (regcomp(&re, pat, REG_EXTENDED | REG_ICASE) != 0)
        return false;
    bool ok = (regexec(&re, str, (size_t)(nm > 0 ? nm : 0),
                       nm > 0 ? m : NULL, 0) == 0);
    regfree(&re);
    return ok;
}

static void copy_match(const char *str, const regmatch_t *m,
                       char *out, int n)
{
    int len = (int)(m->rm_eo - m->rm_so);
    if (len >= n) len = n - 1;
    memcpy(out, str + m->rm_so, len);
    out[len] = '\0';
}

static double match_double(const char *str, const regmatch_t *m)
{
    char buf[64] = {0};
    copy_match(str, m, buf, sizeof(buf));
    char clean[64];
    int j = 0;
    for (int i = 0; buf[i] && j < 63; i++)
        if (buf[i] != ',') clean[j++] = buf[i];
    clean[j] = '\0';
    return atof(clean);
}

/* ── date normalisation ─────────────────────────────────────────────── */

/* Convert any raw bank date (DD-MM-YY, DD-Mon-YY, DD/MM/YYYY …)
   into DD-MM-YYYY for consistent storage and comparison. */
static void normalize_date(const char *raw, char *out, int n)
{
    static const char *MON[] = {
        "jan","feb","mar","apr","may","jun",
        "jul","aug","sep","oct","nov","dec"
    };

    char work[32] = {0};
    strncpy(work, raw, sizeof(work) - 1);
    for (int i = 0; work[i]; i++)
        work[i] = (char)tolower((unsigned char)work[i]);

    /* split on '-' or '/' */
    char *parts[3] = { work, NULL, NULL };
    int pi = 1;
    for (int i = 0; work[i] && pi < 3; i++) {
        if (work[i] == '-' || work[i] == '/') {
            work[i] = '\0';
            parts[pi++] = work + i + 1;
        }
    }

    if (pi < 3) {
        strncpy(out, raw, n - 1);
        out[n - 1] = '\0';
        return;
    }

    char dd[4] = {0}, mm[4] = {0}, yyyy[8] = {0};

    snprintf(dd, sizeof(dd), "%02d", atoi(parts[0]));

    if (isalpha((unsigned char)parts[1][0])) {
        for (int i = 0; i < 12; i++) {
            if (strncmp(parts[1], MON[i], 3) == 0) {
                snprintf(mm, sizeof(mm), "%02d", i + 1);
                break;
            }
        }
        if (!mm[0]) strncpy(mm, "00", 3);
    } else {
        snprintf(mm, sizeof(mm), "%02d", atoi(parts[1]));
    }

    if (strlen(parts[2]) == 2)
        snprintf(yyyy, sizeof(yyyy), "20%s", parts[2]);
    else
        strncpy(yyyy, parts[2], sizeof(yyyy) - 1);

    snprintf(out, n, "%s-%s-%s", dd, mm, yyyy);
}

/* ── public API ─────────────────────────────────────────────────────── */

bool parse_sms(const char *sms, Transaction *txn)
{
    memset(txn, 0, sizeof(*txn));
    txn->balance = -1.0;

    regmatch_t m[6];

    /* 1. Transaction type */
    if (regex_match("debit", sms, 0, NULL))
        strncpy(txn->type, "DEBIT", MAX_TYPE_LEN - 1);
    else if (regex_match("credit", sms, 0, NULL))
        strncpy(txn->type, "CREDIT", MAX_TYPE_LEN - 1);
    else
        return false;

    /* 2. Amount – first "Rs.X" or "INR X" in the message */
    if (!regex_match("(Rs\\.?|INR)[[:space:]]*([0-9,]+\\.?[0-9]*)",
                     sms, 3, m))
        return false;
    txn->amount = match_double(sms, &m[2]);

    /* 3. Date – prefer "DD-Mon-YY/YYYY", fall back to "DD-MM-YY/YYYY" */
    char raw_date[32] = {0};
    if (regex_match("([0-9]{1,2}[-][A-Za-z]{3}[-][0-9]{2,4})", sms, 2, m))
        copy_match(sms, &m[1], raw_date, sizeof(raw_date));
    else if (regex_match("([0-9]{1,2}[-/][0-9]{2}[-/][0-9]{2,4})", sms, 2, m))
        copy_match(sms, &m[1], raw_date, sizeof(raw_date));

    if (raw_date[0])
        normalize_date(raw_date, txn->date, sizeof(txn->date));
    else
        strncpy(txn->date, "unknown", sizeof(txn->date) - 1);

    /* 4. Account (last 4 digits after A/C / Acct / Account) */
    if (regex_match("([Aa]/[Cc]|[Aa]cct|[Aa]ccount)[^0-9]*([0-9]{4})",
                    sms, 3, m)) {
        char last4[8] = {0};
        copy_match(sms, &m[2], last4, sizeof(last4));
        snprintf(txn->account, MAX_ACCT_LEN, "XX%s", last4);
    }

    /* 5. Available balance – try several keyword spellings */
    static const char *BAL_PATS[] = {
        "[Aa]vl[[:space:]]+[Bb]al[^0-9]*(Rs\\.?[[:space:]]*)?([0-9,]+\\.?[0-9]*)",
        "[Aa]vbl[[:space:]]+[Bb]al[^0-9]*(Rs\\.?[[:space:]]*)?([0-9,]+\\.?[0-9]*)",
        "[Aa]vailable[[:space:]]+[Bb]al[^0-9]*(Rs\\.?[[:space:]]*)?([0-9,]+\\.?[0-9]*)",
        NULL
    };
    for (int i = 0; BAL_PATS[i] && txn->balance < 0; i++)
        if (regex_match(BAL_PATS[i], sms, 3, m))
            txn->balance = match_double(sms, &m[2]);

    /* 6. Description: Info field, VPA, or generic to/from */
    if (regex_match("[Ii]nfo:?[[:space:]]*([A-Za-z0-9@._/-]+)", sms, 2, m) ||
        regex_match("[Tt]o VPA[[:space:]]+([A-Za-z0-9@._/-]+)", sms, 2, m) ||
        regex_match("[Tt]o ([A-Za-z][A-Za-z0-9@._/-]*)", sms, 2, m) ||
        regex_match("[Ff]rom ([A-Za-z][A-Za-z0-9@._/-]*)", sms, 2, m))
        copy_match(sms, &m[1], txn->description, MAX_DESC_LEN - 1);

    return true;
}
