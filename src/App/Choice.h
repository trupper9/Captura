#ifndef CAPTURA_CHOICE_H
#define CAPTURA_CHOICE_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "WinRt.h"

// ComboBox with typed values: shows labels and returns the chosen value (the same as the Downloader's).
template <typename Value>
class Choice {
public:
    using Option = std::pair<std::wstring, Value>;

    Choice() = default;

    Choice(winrt::Microsoft::UI::Xaml::Controls::ComboBox box, std::vector<Option> options)
        : m_box(std::move(box)), m_options(std::move(options))
    {
        for (const Option& option : m_options) {
            m_box.Items().Append(winrt::box_value(winrt::hstring(option.first)));
        }
    }

    void set(const Value& value)
    {
        for (std::size_t i = 0; i < m_options.size(); ++i) {
            if (m_options[i].second == value) {
                m_box.SelectedIndex(static_cast<std::int32_t>(i));
                return;
            }
        }

        m_box.SelectedIndex(0);
    }

    Value get() const
    {
        const std::int32_t index = m_box.SelectedIndex();

        if (index < 0 || static_cast<std::size_t>(index) >= m_options.size()) {
            return m_options.front().second;
        }

        return m_options[static_cast<std::size_t>(index)].second;
    }

    winrt::Microsoft::UI::Xaml::Controls::ComboBox box() const
    {
        return m_box;
    }

private:
    winrt::Microsoft::UI::Xaml::Controls::ComboBox m_box{nullptr};
    std::vector<Option> m_options;
};

#endif
