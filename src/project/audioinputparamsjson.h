#ifndef MU_PROJECT_AUDIOINPUTPARAMSJSON_H
#define MU_PROJECT_AUDIOINPUTPARAMSJSON_H

#include <string>
#include <map>
#include <QString>
#include <QList>
#include <QJsonValue>
#include <QByteArray>
#include "types/string.h"
#include "audio/common/audiotypes.h"
#include <QJsonObject>
#include <boost/range/algorithm/find_if.hpp>
#include <boost/range/algorithm/transform.hpp>
#include <iterator>
#include <utility>

#include "audio/common/audioutils.h"

namespace mu::project::audioSettingsJson {
using namespace muse::audio;

inline auto resourceTypeFromString(const QString& string) -> AudioResourceType
{
    const auto resource = boost::range::find_if(RESOURCE_TYPE_MAP, [&string](const auto& pair) -> bool {
        return pair.second == string;
    });
    return resource == RESOURCE_TYPE_MAP.cend() ? AudioResourceType::Undefined : resource->first;
}

inline auto attributesFromJson(const QJsonObject& object) -> AudioResourceAttributes
{
    AudioResourceAttributes result;

    const auto keys = object.keys();
    boost::range::transform(keys, std::inserter(result, result.end()),
                            [&object](const QString& key) -> AudioResourceAttributes::value_type {
        return std::make_pair(muse::String::fromQString(key), muse::String::fromQString(object.value(key).toString()));
    });

    return result;
}

inline auto unitConfigFromJson(const QJsonObject& object) -> AudioUnitConfig
{
    AudioUnitConfig result;

    for (const QString& key : object.keys()) {
        QByteArray const base = QByteArray::fromBase64(object.value(key).toString().toUtf8());
        result.emplace(key.toStdString(), base.toStdString());
    }

    return result;
}

inline auto resourceMetaFromJson(const QJsonObject& object) -> AudioResourceMeta
{
    AudioResourceMeta result;
    result.id = object.value("id").toString().toStdString();
    result.hasNativeEditorSupport = object.value("hasNativeEditorSupport").toBool();
    result.vendor = object.value("vendor").toString().toStdString();
    result.type = resourceTypeFromString(object.value("type").toString());
    result.attributes = attributesFromJson(object.value("attributes").toObject());

    return result;
}

inline auto inputParamsFromJson(const QJsonObject& object) -> AudioInputParams
{
    AudioInputParams result;
    result.resourceMeta = resourceMetaFromJson(object.value("resourceMeta").toObject());
    result.configuration = unitConfigFromJson(object.value("unitConfiguration").toObject());

    return result;
}

inline auto attributesToJson(const AudioResourceAttributes& attributes) -> QJsonObject
{
    QJsonObject result;

    for (const auto& pair : attributes) {
        result.insert(pair.first.toQString(), pair.second.toQString());
    }

    return result;
}

inline auto unitConfigToJson(const AudioUnitConfig& config) -> QJsonObject
{
    QJsonObject result;

    for (const auto& pair : config) {
        QByteArray const byteArray = QByteArray::fromRawData(pair.second.c_str(), static_cast<int>(pair.second.size()));
        result.insert(QString::fromStdString(pair.first), QString(byteArray.toBase64()));
    }

    return result;
}

inline auto resourceMetaToJson(const AudioResourceMeta& meta) -> QJsonObject
{
    QJsonObject result;
    result.insert("id", QString::fromStdString(meta.id));
    result.insert("hasNativeEditorSupport", meta.hasNativeEditorSupport);
    result.insert("vendor", QString::fromStdString(meta.vendor));
    result.insert("type", audioResourceTypeToString(meta.type).toQString());
    result.insert("attributes", attributesToJson(meta.attributes));

    return result;
}

inline auto inputParamsToJson(const AudioInputParams& params) -> QJsonObject
{
    QJsonObject result;
    result.insert("resourceMeta", resourceMetaToJson(params.resourceMeta));
    result.insert("unitConfiguration", unitConfigToJson(params.configuration));

    return result;
}
}

#endif
