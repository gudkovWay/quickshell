#pragma once

#include <qobject.h>
#include <qtmetamacros.h>

class TestCoverImage: public QObject {
	Q_OBJECT;

private slots:
	static void decodeSize_data();
	static void decodeSize();
	static void missingFile();
};
