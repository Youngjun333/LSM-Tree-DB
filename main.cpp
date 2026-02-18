/**
 * main.c — CLI driver for the LSM-tree storage engine.
 *
 * Provides a simple interactive REPL and batch-mode interface for
 * testing the engine. Also serves as a usage example.
 *
 * Usage:
 *   ./lsmdb [db_path]          — interactive REPL
 *   ./lsmdb [db_path] < cmds   — batch mode (pipe commands)
 *
 * Commands:
 *   put <key> <value>    — insert or update a key
 *   get <key>            — read a key
 *   delete <key>         — delete a key
 *   scan <start> <end>   — range scan (inclusive)
 *   txn begin [ro]       — begin a transaction (optionally read-only)
 *   txn put <key> <val>  — write within transaction
 *   txn get <key>        — read within transaction
 *   txn commit           — commit transaction
 *   txn abort            — abort transaction
 *   info                 — print engine stats
 *   quit / exit          — close and exit
 */
#include "engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

static lsm_engine_t g_engine;
static volatile sig_atomic_t g_running = 1;

static void signal_handler(int sig)
{
    (void)sig;
    g_running = 0;
}

/* ─── Command Helpers ──────────────────────────────────────── */

static void cmd_put(lsm_engine_t *engine, const char *key, const char *value)
{
    /*
     * TODO 1: Implement the put command.
     *
     * Requirements:
     *   - Construct lsm_slice_t for key and value
     *   - Call lsm_put(engine, &k, &v)
     *   - Print "OK" on success or the error code on failure
     */

    lsm_slice_t k = { .data = (const uint8_t *)key,   .len = (uint32_t)strlen(key) };
    lsm_slice_t v = { .data = (const uint8_t *)value,  .len = (uint32_t)strlen(value) };

    lsm_status_t status = engine->put(&k, &v);
    if (status == LSM_OK) {
        printf("OK\n");
    } else {
        printf("ERROR: put failed with status %d\n", status);
    }
}

static void cmd_get(lsm_engine_t *engine, const char *key)
{
    /*
     * TODO 2: Implement the get command.
     *
     * Requirements:
     *   - Call lsm_get(engine, &k, &value_out, &value_len)
     *   - Print the value on success
     *   - Print "NOT FOUND" if key doesn't exist
     *   - Free the returned value buffer
     */

    lsm_slice_t k = { .data = (const uint8_t *)key, .len = (uint32_t)strlen(key) };
    uint8_t *value_out = nullptr;
    size_t value_len = 0;

    lsm_status_t status = engine->get(&k, &value_out, &value_len);
    if (status == LSM_OK) {
        printf("%.*s\n", (int)value_len, value_out);
        free(value_out);
    } else if (status == LSM_ERR_NOT_FOUND) {
        printf("NOT FOUND\n");
    } else {
        printf("ERROR: get failed with status %d\n", status);
    }
}

static void cmd_delete(lsm_engine_t *engine, const char *key)
{
    /*
     * TODO 3: Implement the delete command.
     *
     * Requirements:
     *   - Call lsm_delete(engine, &k)
     *   - Print "OK" on success
     */

    lsm_slice_t k = { .data = (const uint8_t *)key, .len = (uint32_t)strlen(key) };

    lsm_status_t status = engine->del(&k);
    if (status == LSM_OK) {
        printf("OK\n");
    } else {
        printf("ERROR: delete failed with status %d\n", status);
    }
}

static void cmd_info(lsm_engine_t *engine)
{
    /*
     * TODO 4: Print engine statistics.
     *
     * Display:
     *   - Active memtable: entry count, memory usage
     *   - Immutable memtable: exists or not
     *   - Per-level SSTable count
     *   - Current sequence number
     *   - Active snapshots count
     *
     * Example output:
     *   === Engine Info ===
     *   Memtable entries:    15234
     *   Memtable memory:     4.2 MB
     *   Immutable memtable:  none
     *   Level 0: 3 SSTables
     *   Level 1: 10 SSTables
     *   Level 2: 45 SSTables
     *   Current seq:         982341
     *   Active snapshots:    2
     */

    printf("=== Engine Info ===\n");
    if (engine->active_memtable) {
        printf("  Memtable entries:    %zu\n", engine->active_memtable->size());
        printf("  Memtable memory:     %.1f MB\n",
               engine->active_memtable->memory_usage() / (1024.0 * 1024.0));
    }
    printf("  Immutable memtable:  %s\n",
           LSM_ATOMIC_LOAD(&engine->imm_memtable) ? "flushing" : "none");

    for (int i = 0; i < engine->opts.max_levels; i++) {
        if (engine->levels[i].count > 0) {
            printf("  Level %d:             %zu SSTables\n", i, engine->levels[i].count);
        }
    }
    printf("  Current seq:         %lu\n",
           (unsigned long)LSM_ATOMIC_LOAD(&engine->mvcc.next_seq));
    printf("  Active snapshots:    %zu\n",
           LSM_ATOMIC_LOAD(&engine->mvcc.snapshot_count));
}

/* ─── Transaction State ────────────────────────────────────── */

static lsm_txn_t  g_txn;
static bool        g_in_txn = false;

static void cmd_txn(lsm_engine_t *engine, const char *subcmd,
                    const char *arg1, const char *arg2)
{
    /*
     * TODO 5: Implement transaction commands.
     *
     * Subcmds:
     *   "begin" [arg1="ro" for read-only]
     *   "put" arg1=key arg2=value
     *   "get" arg1=key
     *   "delete" arg1=key
     *   "commit"
     *   "abort"
     */

    if (strcmp(subcmd, "begin") == 0) {
        if (g_in_txn) {
            printf("ERROR: already in a transaction\n");
            return;
        }
        bool ro = (arg1 != nullptr && strcmp(arg1, "ro") == 0);
        lsm_status_t s = engine->txn_begin(&g_txn, ro);
        if (s == LSM_OK) {
            g_in_txn = true;
            printf("OK (txn_id=%lu, snapshot=%lu%s)\n",
                   (unsigned long)g_txn.txn_id,
                   (unsigned long)g_txn.read_seq,
                   ro ? ", read-only" : "");
        } else {
            printf("ERROR: begin failed with status %d\n", s);
        }
    } else if (strcmp(subcmd, "commit") == 0) {
        if (!g_in_txn) { printf("ERROR: no active transaction\n"); return; }
        lsm_status_t s = engine->txn_commit(&g_txn);
        g_in_txn = false;
        printf("%s\n", s == LSM_OK ? "COMMITTED" : "ERROR");
    } else if (strcmp(subcmd, "abort") == 0) {
        if (!g_in_txn) { printf("ERROR: no active transaction\n"); return; }
        engine->txn_abort(&g_txn);
        g_in_txn = false;
        printf("ABORTED\n");
    } else if (strcmp(subcmd, "put") == 0) {
        if (!g_in_txn) { printf("ERROR: no active transaction\n"); return; }
        if (!arg1 || !arg2) { printf("ERROR: usage: txn put <key> <val>\n"); return; }
        lsm_slice_t k = { .data = (const uint8_t *)arg1, .len = (uint32_t)strlen(arg1) };
        lsm_slice_t v = { .data = (const uint8_t *)arg2, .len = (uint32_t)strlen(arg2) };
        lsm_status_t s = engine->txn_put(&g_txn, &k, &v);
        printf("%s\n", s == LSM_OK ? "OK" : "ERROR");
    } else if (strcmp(subcmd, "get") == 0) {
        if (!g_in_txn) { printf("ERROR: no active transaction\n"); return; }
        if (!arg1) { printf("ERROR: usage: txn get <key>\n"); return; }
        lsm_slice_t k = { .data = (const uint8_t *)arg1, .len = (uint32_t)strlen(arg1) };
        uint8_t *val;
        size_t vlen;
        lsm_status_t s = engine->txn_get(&g_txn, &k, &val, &vlen);
        if (s == LSM_OK) { printf("%.*s\n", (int)vlen, val); free(val); }
        else if (s == LSM_ERR_NOT_FOUND) { printf("NOT FOUND\n"); }
        else { printf("ERROR: %d\n", s); }
    } else if (strcmp(subcmd, "delete") == 0) {
        if (!g_in_txn) { printf("ERROR: no active transaction\n"); return; }
        if (!arg1) { printf("ERROR: usage: txn delete <key>\n"); return; }
        lsm_slice_t k = { .data = (const uint8_t *)arg1, .len = (uint32_t)strlen(arg1) };
        lsm_status_t s = engine->txn_delete(&g_txn, &k);
        printf("%s\n", s == LSM_OK ? "OK" : "ERROR");
    } else {
        printf("ERROR: unknown txn subcommand '%s'\n", subcmd);
    }
}

/* ─── REPL ─────────────────────────────────────────────────── */

static void repl(lsm_engine_t *engine)
{
    char line[4096];
    printf("lsmdb> ");
    fflush(stdout);

    while (g_running && fgets(line, sizeof(line), stdin)) {
        char *tokens[4] = {nullptr};
        int ntok = 0;
        char *saveptr = nullptr;
        char *tok = nullptr;

        /* Strip trailing newline */
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[--len] = '\0';
        if (len == 0) goto prompt;

        /* Tokenize */
        tok = strtok_r(line, " \t", &saveptr);
        while (tok && ntok < 4) {
            tokens[ntok++] = tok;
            tok = strtok_r(nullptr, " \t", &saveptr);
        }

        if (ntok == 0) goto prompt;

        /* Dispatch */
        if (strcmp(tokens[0], "put") == 0) {
            if (ntok < 3) { printf("Usage: put <key> <value>\n"); goto prompt; }
            cmd_put(engine, tokens[1], tokens[2]);
        } else if (strcmp(tokens[0], "get") == 0) {
            if (ntok < 2) { printf("Usage: get <key>\n"); goto prompt; }
            cmd_get(engine, tokens[1]);
        } else if (strcmp(tokens[0], "delete") == 0 || strcmp(tokens[0], "del") == 0) {
            if (ntok < 2) { printf("Usage: delete <key>\n"); goto prompt; }
            cmd_delete(engine, tokens[1]);
        } else if (strcmp(tokens[0], "txn") == 0) {
            if (ntok < 2) { printf("Usage: txn <begin|commit|abort|put|get|delete> ...\n"); goto prompt; }
            cmd_txn(engine, tokens[1], ntok > 2 ? tokens[2] : nullptr,
                    ntok > 3 ? tokens[3] : nullptr);
        } else if (strcmp(tokens[0], "info") == 0) {
            cmd_info(engine);
        } else if (strcmp(tokens[0], "quit") == 0 || strcmp(tokens[0], "exit") == 0) {
            break;
        } else {
            printf("Unknown command: %s\n", tokens[0]);
            printf("Commands: put, get, delete, txn, info, quit\n");
        }

prompt:
        printf("lsmdb> ");
        fflush(stdout);
    }
}

/* ─── Main ─────────────────────────────────────────────────── */

int main(int argc, char **argv)
{
    /*
     * TODO 6: Wire up the main entry point.
     *
     * Requirements:
     *   - Parse optional db_path argument (default: ./lsmdb)
     *   - Install signal handler for SIGINT (graceful shutdown)
     *   - Initialize engine with lsm_open()
     *   - Run the REPL
     *   - On exit: abort any active transaction, close engine
     *   - Return 0 on success, 1 on engine failure
     */

    /* Parse args */
    const char *db_path = (argc > 1) ? argv[1] : "./lsmdb";

    /* Signal handling for graceful shutdown */
    struct sigaction sa = { .sa_handler = signal_handler };
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);

    /* Initialize engine */
    lsm_options_t opts = lsm_default_options();
    snprintf(opts.db_path, sizeof(opts.db_path), "%s", db_path);

    printf("Opening database at: %s\n", opts.db_path);
    lsm_status_t status = g_engine.open(&opts);
    if (status != LSM_OK) {
        fprintf(stderr, "Failed to open database: error %d\n", status);
        return 1;
    }

    printf("LSM Engine ready. Type 'help' or 'quit'.\n");
    repl(&g_engine);

    /* Cleanup */
    if (g_in_txn) {
        printf("\nAborting active transaction...\n");
        g_engine.txn_abort(&g_txn);
    }

    printf("\nClosing database...\n");
    printf("Done.\n");
    return 0;
}
