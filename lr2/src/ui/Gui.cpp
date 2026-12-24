#include "UiSupport.h"
#include "../benchmark/Benchmark.h"
#include <wx/listctrl.h>
#include <wx/notebook.h>
#include <wx/splitter.h>
#include <wx/stdpaths.h>
#include <wx/wx.h>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <functional>
#include <future>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <utility>

namespace {
    constexpr int ContentFontSize = 22;

    wxString ToWx(std::string_view text) {
        return text.empty() ? wxString{} : wxString::FromUTF8(text.data(), text.size());
    }

    std::string FromWx(const wxString& text) {
        const auto bytes = text.utf8_str();
        return bytes.data() == nullptr ? std::string{} : std::string(bytes.data(), bytes.length());
    }

    std::size_t Number(const wxTextCtrl& field) {
        return ReadUnsigned(Trim(FromWx(field.GetValue())));
    }

    std::filesystem::path ProjectPath(std::string_view path) {
        const auto executable = FromWx(wxStandardPaths::Get().GetExecutablePath());
        return std::filesystem::weakly_canonical(executable).parent_path().parent_path() / path;
    }

    wxTextCtrl* TextBox(wxWindow* parent, long style) {
        auto* text = new wxTextCtrl(parent, wxID_ANY, {}, wxDefaultPosition, wxDefaultSize,
                                    wxTE_MULTILINE | style);
        text->SetFont(wxFontInfo(ContentFontSize).Family(wxFONTFAMILY_TELETYPE));
        return text;
    }

    wxTextCtrl* NumberField(wxWindow* parent, std::size_t value, const wxString& name) {
        auto* field = new wxTextCtrl(parent, wxID_ANY, ToWx(std::to_string(value)),
                                     wxDefaultPosition, parent->FromDIP(wxSize(58, -1)));
        field->SetName(name);
        return field;
    }

    wxStaticText* Heading(wxWindow* parent, const wxString& title) {
        auto* heading = new wxStaticText(parent, wxID_ANY, title);
        heading->SetFont(wxFontInfo(24).Bold());
        return heading;
    }

    class IndexList final : public wxListCtrl {
    public:
        explicit IndexList(wxWindow* parent)
            : wxListCtrl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                         wxLC_REPORT | wxLC_VIRTUAL | wxLC_SINGLE_SEL) {
            SetFont(wxFontInfo(ContentFontSize));
            AppendColumn(L"Слово", wxLIST_FORMAT_LEFT, FromDIP(150));
            AppendColumn(L"Страницы", wxLIST_FORMAT_LEFT, FromDIP(205));
            Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
                const int width = GetClientSize().x;
                SetColumnWidth(0, std::max(FromDIP(96), width * 2 / 5));
                SetColumnWidth(1, std::max(FromDIP(130), width - GetColumnWidth(0) - FromDIP(4)));
                event.Skip();
            });
        }

        void SetEntries(std::shared_ptr<const Session> session, AlphabeticIndex::Entries entries) {
            entries_ = std::move(entries);
            session_ = std::move(session);
            SetItemCount(entries_.GetSize());
            Refresh();
        }

    private:
        std::shared_ptr<const Session> session_;
        AlphabeticIndex::Entries entries_;

        wxString OnGetItemText(long row, long column) const override {
            if (row < 0 || row >= entries_.GetSize())
                return {};
            const auto& entry = *entries_[static_cast<int>(row)];
            return column == 0 ? ToWx(entry.key.Text()) : ToWx(PagesText(entry.value));
        }
    };

    class LabFrame final : public wxFrame {
    public:
        LabFrame();

    private:
        wxTextCtrl* source_ = nullptr;
        wxTextCtrl* pageSize_ = nullptr;
        wxTextCtrl* lineWidth_ = nullptr;
        wxChoice* structure_ = nullptr;
        wxTextCtrl* pageNumber_ = nullptr;
        wxStaticText* pageCaption_ = nullptr;
        wxButton* previous_ = nullptr;
        wxButton* next_ = nullptr;
        wxTextCtrl* pageText_ = nullptr;
        wxTextCtrl* query_ = nullptr;
        wxStaticText* searchResult_ = nullptr;
        IndexList* words_ = nullptr;
        wxTextCtrl* comparison_ = nullptr;
        wxButton* compareButton_ = nullptr;
        wxButton* benchmarkButton_ = nullptr;
        std::shared_ptr<const Session> session_ = std::make_shared<Session>(BuildSession({}, {}));
        PageNumber page_ = 0;
        bool dirty_ = false;
        std::future<std::string> measurement_;
        std::shared_ptr<const Session> measurementSession_;
        wxTimer measurementTimer_{this};

        wxPanel* MakeSource(wxWindow* parent);
        wxPanel* MakePages(wxWindow* parent);
        wxPanel* MakeResults(wxWindow* parent);
        void MarkDirty();
        void ApplyText(std::string text, bool replaceSource);
        void Build();
        void OpenText();
        void Generate();
        void ShowPage(PageNumber page);
        void GoToPage();
        void Find();
        void Compare();
        void Benchmark();
        void StartMeasurement(std::function<std::string()> job, const wxString& pending,
                              std::shared_ptr<const Session> session = {});
        void FinishMeasurement();
        void OpenGraph();
        void ShowError(const std::exception& error);
    };

    LabFrame::LabFrame()
        : wxFrame(nullptr, wxID_ANY, L"Алфавитный указатель") {
        SetClientSize(FromDIP(wxSize(1140, 650)));
        SetMinClientSize(FromDIP(wxSize(850, 460)));
        CreateStatusBar();
        SetStatusText(L"Введи текст и нажми «Построить»");

        auto* project = new wxSplitterWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxSP_LIVE_UPDATE);
        auto* output = new wxSplitterWindow(project, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxSP_LIVE_UPDATE);
        auto* source = MakeSource(project);
        auto* pages = MakePages(output);
        auto* results = MakeResults(output);
        project->SetMinimumPaneSize(FromDIP(285));
        output->SetMinimumPaneSize(FromDIP(200));
        project->Bind(wxEVT_SPLITTER_SASH_POS_CHANGING, [project](wxSplitterEvent& event) {
            const int rightMin = project->FromDIP(515);
            const int limit = project->GetClientSize().x - rightMin;
            event.SetSashPosition(std::min(event.GetSashPosition(), limit));
        });
        output->Bind(wxEVT_SPLITTER_SASH_POS_CHANGING, [output](wxSplitterEvent& event) {
            const int limit = output->GetClientSize().x - output->FromDIP(300);
            event.SetSashPosition(std::min(event.GetSashPosition(), limit));
        });
        output->SplitVertically(pages, results, FromDIP(300));
        project->SplitVertically(source, output, FromDIP(355));
        auto* content = new wxBoxSizer(wxVERTICAL);
        content->Add(project, 1, wxEXPAND);
        SetSizer(content);
        Layout();
        project->UpdateSize();
        project->SetSashPosition(FromDIP(355));
        project->UpdateSize();
        output->SetSashPosition(FromDIP(300));
        output->UpdateSize();
        project->SetSashGravity(0.32);
        output->SetSashGravity(0.40);

        auto* file = new wxMenu();
        file->Append(wxID_OPEN, L"Открыть текст…\tCtrl+O");
        file->Append(wxID_EXIT, L"Закрыть\tCtrl+Q");
        auto* menu = new wxMenuBar();
        menu->Append(file, L"Файл");
        SetMenuBar(menu);
        Bind(wxEVT_MENU, [this](wxCommandEvent&) { OpenText(); }, wxID_OPEN);
        Bind(wxEVT_MENU, [this](wxCommandEvent&) { Close(); }, wxID_EXIT);
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) { FinishMeasurement(); }, measurementTimer_.GetId());
        ShowPage(0);
        source_->SetFocus();
        Centre();
    }

    wxPanel* LabFrame::MakeSource(wxWindow* parent) {
        auto* panel = new wxPanel(parent);
        auto* column = new wxBoxSizer(wxVERTICAL);
        const int space = FromDIP(10);
        column->Add(Heading(panel, L"Исходный текст"), 0, wxLEFT | wxRIGHT | wxTOP, space);
        auto* actions = new wxBoxSizer(wxHORIZONTAL);
        auto* open = new wxButton(panel, wxID_ANY, L"Открыть файл…");
        auto* generate = new wxButton(panel, wxID_ANY, L"Генератор…");
        actions->Add(open, 0, wxRIGHT, space);
        actions->Add(generate);
        column->Add(actions, 0, wxALL, space);
        source_ = TextBox(panel, 0);
        source_->SetName(L"Исходный текст");
        column->Add(source_, 1, wxEXPAND | wxLEFT | wxRIGHT, space);

        const Options defaults;
        auto* sizes = new wxBoxSizer(wxHORIZONTAL);
        sizes->Add(new wxStaticText(panel, wxID_ANY, L"Страница"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, space / 2);
        pageSize_ = NumberField(panel, defaults.pageSize, L"Размер страницы");
        sizes->Add(pageSize_, 0, wxRIGHT, space);
        sizes->Add(new wxStaticText(panel, wxID_ANY, L"Строка"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, space / 2);
        lineWidth_ = NumberField(panel, defaults.lineWidth, L"Ширина строки");
        sizes->Add(lineWidth_);
        column->Add(sizes, 0, wxALL, space);

        auto* controls = new wxBoxSizer(wxHORIZONTAL);
        structure_ = new wxChoice(panel, wxID_ANY);
        structure_->Append(ToWx(StructureName(IndexKind::Tree)));
        structure_->Append(ToWx(StructureName(IndexKind::Hash)));
        structure_->SetSelection(0);
        structure_->SetName(L"Структура указателя");
        auto* build = new wxButton(panel, wxID_ANY, L"Построить");
        controls->Add(structure_, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, space);
        controls->Add(build);
        column->Add(controls, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, space);
        panel->SetSizer(column);

        open->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { OpenText(); });
        generate->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Generate(); });
        build->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Build(); });
        const auto mark = [this](wxCommandEvent&) { MarkDirty(); };
        source_->Bind(wxEVT_TEXT, mark);
        pageSize_->Bind(wxEVT_TEXT, mark);
        lineWidth_->Bind(wxEVT_TEXT, mark);
        structure_->Bind(wxEVT_CHOICE, mark);
        return panel;
    }

    wxPanel* LabFrame::MakePages(wxWindow* parent) {
        auto* panel = new wxPanel(parent);
        auto* column = new wxBoxSizer(wxVERTICAL);
        const int space = FromDIP(10);
        column->Add(Heading(panel, L"Страницы"), 0, wxLEFT | wxRIGHT | wxTOP, space);
        auto* navigation = new wxBoxSizer(wxHORIZONTAL);
        previous_ = new wxButton(panel, wxID_ANY, L"‹", wxDefaultPosition, FromDIP(wxSize(36, -1)), wxBU_EXACTFIT);
        next_ = new wxButton(panel, wxID_ANY, L"›", wxDefaultPosition, FromDIP(wxSize(36, -1)), wxBU_EXACTFIT);
        previous_->SetToolTip(L"Предыдущая страница");
        next_->SetToolTip(L"Следующая страница");
        pageNumber_ = new wxTextCtrl(panel, wxID_ANY, {}, wxDefaultPosition, FromDIP(wxSize(53, -1)),
                                     wxTE_PROCESS_ENTER);
        pageNumber_->SetName(L"Номер страницы");
        pageCaption_ = new wxStaticText(panel, wxID_ANY, L" ", wxDefaultPosition, wxDefaultSize,
                                        wxST_NO_AUTORESIZE | wxST_ELLIPSIZE_END);
        navigation->Add(previous_, 0, wxRIGHT, space / 2);
        navigation->Add(pageNumber_, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, space / 2);
        navigation->Add(next_);
        column->Add(navigation, 0, wxEXPAND | wxALL, space);
        column->Add(pageCaption_, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, space);
        pageText_ = TextBox(panel, wxTE_READONLY | wxTE_DONTWRAP);
        pageText_->SetName(L"Текст страницы");
        column->Add(pageText_, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, space);
        panel->SetSizer(column);

        previous_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (page_ > 1)
                ShowPage(page_ - 1);
        });
        next_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (page_ < session_->layout.pageCount)
                ShowPage(page_ + 1);
        });
        pageNumber_->Bind(wxEVT_TEXT_ENTER, [this](wxCommandEvent&) { GoToPage(); });
        return panel;
    }

    wxPanel* LabFrame::MakeResults(wxWindow* parent) {
        auto* panel = new wxPanel(parent);
        auto* tabs = new wxNotebook(panel, wxID_ANY);
        auto* index = new wxPanel(tabs);
        auto* indexColumn = new wxBoxSizer(wxVERTICAL);
        const int space = FromDIP(10);
        auto* search = new wxBoxSizer(wxHORIZONTAL);
        query_ = new wxTextCtrl(index, wxID_ANY, {}, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
        query_->SetFont(wxFontInfo(ContentFontSize));
        query_->SetHint(L"Введи слово");
        query_->SetName(L"Слово для поиска");
        auto* find = new wxButton(index, wxID_ANY, L"Найти");
        search->Add(query_, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, space);
        search->Add(find);
        indexColumn->Add(search, 0, wxEXPAND | wxALL, space);
        searchResult_ = new wxStaticText(index, wxID_ANY, L" ", wxDefaultPosition, wxDefaultSize,
                                         wxST_NO_AUTORESIZE | wxST_ELLIPSIZE_END);
        searchResult_->SetFont(wxFontInfo(ContentFontSize));
        indexColumn->Add(searchResult_, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, space);
        words_ = new IndexList(index);
        indexColumn->Add(words_, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, space);
        index->SetSizer(indexColumn);
        tabs->AddPage(index, L"Указатель", true);

        auto* comparison = new wxPanel(tabs);
        auto* compareColumn = new wxBoxSizer(wxVERTICAL);
        compareButton_ = new wxButton(comparison, wxID_ANY, L"Сравнить на этом тексте");
        benchmarkButton_ = new wxButton(comparison, wxID_ANY, L"Быстрые замеры");
        auto* graph = new wxButton(comparison, wxID_ANY, L"График полного прогона");
        compareColumn->Add(compareButton_, 0, wxALL, space);
        compareColumn->Add(benchmarkButton_, 0, wxLEFT | wxRIGHT | wxBOTTOM, space);
        compareColumn->Add(graph, 0, wxLEFT | wxRIGHT | wxBOTTOM, space);
        comparison_ = TextBox(comparison, wxTE_READONLY | wxTE_DONTWRAP);
        compareColumn->Add(comparison_, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, space);
        comparison->SetSizer(compareColumn);
        tabs->AddPage(comparison, L"Сравнение");

        auto* container = new wxBoxSizer(wxVERTICAL);
        container->Add(tabs, 1, wxEXPAND | wxALL, space / 2);
        panel->SetSizer(container);
        query_->Bind(wxEVT_TEXT_ENTER, [this](wxCommandEvent&) { Find(); });
        find->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Find(); });
        compareButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Compare(); });
        benchmarkButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Benchmark(); });
        graph->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { OpenGraph(); });
        return panel;
    }

    void LabFrame::MarkDirty() {
        dirty_ = true;
        SetStatusText(L"Текст или настройки изменены. Нажми «Построить»");
    }

    void LabFrame::ApplyText(std::string text, bool replaceSource) {
        const Options options{Number(*pageSize_), Number(*lineWidth_),
                              structure_->GetSelection() == 0 ? IndexKind::Tree : IndexKind::Hash};
        auto session = std::make_shared<Session>(BuildSession(std::move(text), options));
        auto entries = session->index.GetSortedEntries();
        if (replaceSource)
            source_->ChangeValue(ToWx(session->text));
        words_->SetEntries(session, std::move(entries));
        session_ = std::move(session);
        dirty_ = false;
        ShowPage(session_->layout.pageCount == 0 ? 0 : 1);
        searchResult_->SetLabel(L" ");
        searchResult_->UnsetToolTip();
        if (!measurement_.valid())
            comparison_->Clear();
        SetStatusText(wxString::Format(L"Слов в тексте: %d   Страниц: %zu   Ключей: %zu",
                                       session_->layout.words.GetSize(), session_->layout.pageCount,
                                       session_->index.GetCount()));
    }

    void LabFrame::Build() {
        try {
            ApplyText(FromWx(source_->GetValue()), false);
        } catch (const std::exception& error) {
            ShowError(error);
        }
    }

    void LabFrame::OpenText() {
        wxFileDialog dialog(this, L"Открыть текст UTF-8", {}, {},
                            L"Текстовые файлы (*.txt)|*.txt|Все файлы|*", wxFD_OPEN | wxFD_FILE_MUST_EXIST);
        if (dialog.ShowModal() != wxID_OK)
            return;
        try {
            ApplyText(ReadTextFile(FromWx(dialog.GetPath())), true);
        } catch (const std::exception& error) {
            ShowError(error);
        }
    }

    void LabFrame::Generate() {
        wxDialog dialog(this, wxID_ANY, L"Сгенерировать текст");
        auto* column = new wxBoxSizer(wxVERTICAL);
        auto* form = new wxFlexGridSizer(2, FromDIP(8), FromDIP(12));
        const auto field = [&](const wxString& title, std::size_t value) {
            auto* input = NumberField(&dialog, value, title);
            form->Add(new wxStaticText(&dialog, wxID_ANY, title), 0, wxALIGN_CENTER_VERTICAL);
            form->Add(input);
            return input;
        };
        const auto* count = field(L"Число слов", 300);
        const auto* vocabulary = field(L"Размер словаря", 60);
        const auto* minimum = field(L"Минимальная длина", 2);
        const auto* maximum = field(L"Максимальная длина", 8);
        const auto* seed = field(L"Начальное значение", 42);
        column->Add(form, 0, wxALL, FromDIP(14));
        column->Add(dialog.CreateSeparatedButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxALL, FromDIP(14));
        dialog.SetSizerAndFit(column);
        if (dialog.ShowModal() != wxID_OK)
            return;
        try {
            const auto value = Number(*seed);
            if (value > std::numeric_limits<std::uint32_t>::max())
                throw std::invalid_argument("Начальное значение превышает допустимый диапазон");
            const auto words = GenerateWords(Number(*count), Number(*vocabulary), Number(*minimum),
                                             Number(*maximum), static_cast<std::uint32_t>(value));
            ApplyText(JoinWords(words, 12), true);
        } catch (const std::exception& error) {
            ShowError(error);
        }
    }

    void LabFrame::ShowPage(PageNumber page) {
        page_ = page;
        const auto& layout = session_->layout;
        previous_->Enable(page > 1);
        next_->Enable(page < layout.pageCount);
        pageNumber_->Enable(page != 0);
        if (page == 0) {
            pageCaption_->SetLabel(L"Страниц нет");
            pageCaption_->UnsetToolTip();
            pageNumber_->ChangeValue({});
            pageText_->ChangeValue({});
            return;
        }
        pageNumber_->ChangeValue(ToWx(std::to_string(page)));
        pageCaption_->SetLabel(wxString::Format(L"Страниц: %zu · лимит: %zu симв.", layout.pageCount,
                                                PageCapacity(page, session_->options.pageSize)));
        pageCaption_->SetToolTip(pageCaption_->GetLabel());
        const auto first = std::lower_bound(layout.lines.begin(), layout.lines.end(), page,
                                           [](const Line& line, PageNumber number) { return line.page < number; });
        std::string text;
        for (auto line = first; line != layout.lines.end() && line->page == page; ++line) {
            text += line->text;
            text += '\n';
        }
        pageText_->ChangeValue(ToWx(text));
        pageText_->ShowPosition(0);
    }

    void LabFrame::GoToPage() {
        try {
            const auto page = Number(*pageNumber_);
            if (page == 0 || page > session_->layout.pageCount)
                throw std::out_of_range("Такой страницы нет");
            ShowPage(page);
        } catch (const std::exception& error) {
            pageNumber_->ChangeValue(ToWx(std::to_string(page_)));
            ShowError(error);
        }
    }

    void LabFrame::Find() {
        try {
            const WordKey key(FromWx(query_->GetValue()));
            if (key.Text().empty())
                throw std::invalid_argument("Введи слово");
            if (dirty_)
                ApplyText(FromWx(source_->GetValue()), false);
            const auto* pages = session_->index.Find(key);
            const auto result = pages != nullptr ? key.Text() + " — страницы " + PagesText(*pages)
                                                 : "Слово «" + key.Text() + "» не найдено";
            searchResult_->SetLabel(ToWx(result));
            searchResult_->SetToolTip(ToWx(result));
        } catch (const std::exception& error) {
            searchResult_->SetLabel(ToWx(error.what()));
            searchResult_->UnsetToolTip();
        }
    }

    void LabFrame::Compare() {
        try {
            if (dirty_)
                ApplyText(FromWx(source_->GetValue()), false);
            const auto session = session_;
            StartMeasurement([session] {
                std::ostringstream output;
                PrintComparison(output, CompareIndexes(session->layout));
                return output.str();
            }, L"Сравниваем структуры…", session);
        } catch (const std::exception& error) {
            comparison_->ChangeValue(ToWx(error.what()));
        }
    }

    void LabFrame::Benchmark() {
        try {
            const auto path = ProjectPath("build/results-quick-gui.csv");
            StartMeasurement([path] {
                std::ostringstream output;
                RunBenchmark(true, path.string(), output);
                return output.str();
            }, L"Идут быстрые замеры…");
        } catch (const std::exception& error) {
            comparison_->ChangeValue(ToWx(error.what()));
        }
    }

    void LabFrame::StartMeasurement(std::function<std::string()> job, const wxString& pending,
                                    std::shared_ptr<const Session> session) {
        if (measurement_.valid())
            return;
        std::packaged_task<std::string()> work(std::move(job));
        auto result = work.get_future();
        std::thread(std::move(work)).detach();
        measurement_ = std::move(result);
        measurementSession_ = std::move(session);
        comparison_->ChangeValue(pending);
        compareButton_->Disable();
        benchmarkButton_->Disable();
        measurementTimer_.Start(80);
    }

    void LabFrame::FinishMeasurement() {
        if (measurement_.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return;
        measurementTimer_.Stop();
        compareButton_->Enable();
        benchmarkButton_->Enable();
        const auto session = std::move(measurementSession_);
        try {
            const auto result = measurement_.get();
            comparison_->ChangeValue(session && session != session_
                ? wxString(L"Текст изменился. Запусти сравнение ещё раз.") : ToWx(result));
        } catch (const std::exception& error) {
            comparison_->ChangeValue(ToWx(std::string("Ошибка: ") + error.what()));
        }
    }

    void LabFrame::OpenGraph() {
        try {
            const auto path = ProjectPath("results/time.png");
            if (!std::filesystem::is_regular_file(path) || !wxLaunchDefaultApplication(ToWx(path.string())))
                throw std::runtime_error("Не удалось открыть results/time.png");
        } catch (const std::exception& error) {
            ShowError(error);
        }
    }

    void LabFrame::ShowError(const std::exception& error) {
        SetStatusText(ToWx(std::string("Ошибка: ") + error.what()));
    }
}

class LabApp final : public wxApp {
public:
    bool OnInit() override {
        SetAppName(L"Алфавитный указатель");
        auto* frame = new LabFrame();
        frame->Show();
        return true;
    }
};

wxIMPLEMENT_APP(LabApp);
