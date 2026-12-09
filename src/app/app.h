#ifndef GAT_APP_H
#define GAT_APP_H

/* Opens the GimmickAudioTool window and runs until it is closed. Returns the exit code. */
int ui_run(void);

/* Applies the saved settings language, so early output (--help) is translated too. */
void app_apply_saved_language(void);

#endif
