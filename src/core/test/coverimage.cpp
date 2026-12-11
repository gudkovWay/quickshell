#include "coverimage.hpp"

#include <qimage.h>
#include <qqmlcomponent.h>
#include <qquickimageprovider.h>
#include <qscopedpointer.h>
#include <qscopeguard.h>
#include <qtemporarydir.h>
#include <qtest.h>
#include <qurl.h>

#include "../generation.hpp"

void TestCoverImage::decodeSize_data() {
	QTest::addColumn<QSize>("nativeSize");
	QTest::addColumn<QSize>("target");
	QTest::addColumn<QSize>("decodedSize");
	QTest::newRow("smaller than screen") << QSize(64, 36) << QSize(256, 144) << QSize(64, 36);
	QTest::newRow("wide") << QSize(512, 216) << QSize(160, 108) << QSize(256, 108);
	QTest::newRow("tall") << QSize(240, 400) << QSize(120, 90) << QSize(120, 200);
	QTest::newRow("one axis smaller") << QSize(320, 60) << QSize(240, 120) << QSize(320, 60);
}

void TestCoverImage::decodeSize() {
	QFETCH(QSize, nativeSize);
	QFETCH(QSize, target);
	QFETCH(QSize, decodedSize);
	QTemporaryDir dir;
	QVERIFY(dir.isValid());
	const auto path = dir.filePath(QStringLiteral("test #1 %20+ лето.png"));
	QImage image(nativeSize, QImage::Format_ARGB32);
	image.fill(QColor(48, 96, 144, 128));
	QVERIFY(image.save(path));

	auto* generation = new EngineGeneration();
	const auto cleanup = qScopeGuard([generation] { generation->destroy(); });
	QQmlComponent component(generation->engine);
	component.setData(R"(
		import QtQuick
		Image {
			required property string path
			asynchronous: true
			fillMode: Image.PreserveAspectCrop
			source: "image://qscover/" + encodeURIComponent(path)
			readonly property bool pending: status === Image.Loading
			readonly property bool loaded: status === Image.Ready
		}
	)", QUrl());
	QVERIFY2(component.isReady(), qPrintable(component.errorString()));
	QScopedPointer<QObject> item(component.createWithInitialProperties({{"path", path}, {"sourceSize", target}}));
	QVERIFY2(item, qPrintable(component.errorString()));
	QTRY_VERIFY(!item->property("pending").toBool());
	QVERIFY(item->property("loaded").toBool());
	QCOMPARE(item->property("implicitWidth").toInt(), decodedSize.width());
	QCOMPARE(item->property("implicitHeight").toInt(), decodedSize.height());
}

void TestCoverImage::missingFile() {
	auto* generation = new EngineGeneration();
	const auto cleanup = qScopeGuard([generation] { generation->destroy(); });
	auto* provider = qobject_cast<QQuickImageProvider*>(generation->engine->imageProvider("qscover"));
	QVERIFY(provider);
	QTemporaryDir dir;
	QVERIFY(dir.isValid());
	const auto path = dir.filePath("missing.png");
	QVERIFY(provider->requestImage(QString::fromLatin1(QUrl::toPercentEncoding(path)), nullptr, QSize(80, 60)).isNull());
}

QTEST_MAIN(TestCoverImage);
