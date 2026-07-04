#pragma once
#include <QDebug>
#define LOG_INFO(ctx, msg)  qInfo() << "[" << ctx << "]" << msg
#define LOG_WARN(ctx, msg)  qWarning() << "[" << ctx << "]" << msg
#define LOG_ERROR(ctx, msg) qCritical() << "[" << ctx << "]" << msg
