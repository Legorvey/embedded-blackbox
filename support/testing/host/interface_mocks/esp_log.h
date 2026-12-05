#ifndef MOCK_ESP_LOG_H
#define MOCK_ESP_LOG_H

#define ESP_LOGI(tag, fmt, ...) ((void)(tag))
#define ESP_LOGW(tag, fmt, ...) ((void)(tag))
#define ESP_LOGE(tag, fmt, ...) ((void)(tag))

#endif /* MOCK_ESP_LOG_H */
