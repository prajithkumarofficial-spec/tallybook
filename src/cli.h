#pragma once

#include <QStringList>

// Handles non-GUI CLI subcommands (`tallybook add`, `tallybook summary`,
// `tallybook list`, `tallybook export`, `tallybook skill install`) so terminal
// workflows and agents can drive TallyBook without a display. Returns an exit code (0/1).
int runCliCommand(const QStringList &args, const QString &dataFilePath = {},
                  const QString &skillTargetPath = {});
bool isGuiInvocation(const QStringList &args);
