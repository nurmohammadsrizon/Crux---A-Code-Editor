#include "crux/syntaxhighlighter.h"
#include "crux/theme.h"

#include <QFileInfo>

namespace crux {

SyntaxHighlighter::SyntaxHighlighter(QTextDocument *document)
    : QSyntaxHighlighter(document) {
    keywordFormat.setForeground(Theme::syntaxKeyword());
    keywordFormat.setFontWeight(QFont::DemiBold);
    typeFormat.setForeground(Theme::syntaxType());
    stringFormat.setForeground(Theme::syntaxString());
    commentFormat.setForeground(Theme::syntaxComment());
    commentFormat.setFontItalic(true);
    numberFormat.setForeground(Theme::syntaxNumber());
    functionFormat.setForeground(Theme::syntaxFunction());
    keyFormat.setForeground(Theme::syntaxKey());
    tagFormat.setForeground(Theme::syntaxTag());
}

void SyntaxHighlighter::setFileName(const QString &fileName) {
    const QString ext = QFileInfo(fileName).suffix().toLower();
    if (ext == "c" || ext == "h" || ext == "cc" || ext == "cpp" ||
        ext == "cxx" || ext == "hpp" || ext == "hh" || ext == "hxx")
        language = "cpp";
    else if (ext == "py" || ext == "pyw") language = "python";
    else if (ext == "js" || ext == "jsx" || ext == "ts" || ext == "tsx") language = "js";
    else if (ext == "java") language = "java";
    else if (ext == "rs") language = "rust";
    else if (ext == "go") language = "go";
    else if (ext == "cs") language = "csharp";
    else if (ext == "json") language = "json";
    else if (ext == "html" || ext == "htm" || ext == "xml" || ext == "svg") language = "html";
    else if (ext == "css" || ext == "scss" || ext == "less") language = "css";
    else if (ext == "sh" || ext == "bash" || ext == "zsh") language = "shell";
    else language = "plain";

    rules.clear();
    QString words;
    if (language == "cpp")
        words = "alignas|alignof|auto|bool|break|case|catch|char|class|const|constexpr|continue|default|delete|do|double|else|enum|explicit|extern|false|float|for|friend|if|inline|int|long|namespace|new|nullptr|operator|private|protected|public|return|short|signed|sizeof|static|struct|switch|template|this|throw|true|try|typedef|typename|union|unsigned|using|virtual|void|volatile|while|include|define|ifdef|ifndef|endif";
    else if (language == "python")
        words = "and|as|assert|async|await|break|class|continue|def|del|elif|else|except|False|finally|for|from|global|if|import|in|is|lambda|None|nonlocal|not|or|pass|raise|return|True|try|while|with|yield";
    else if (language == "js")
        words = "as|async|await|break|case|catch|class|const|continue|debugger|default|delete|do|else|export|extends|false|finally|for|from|function|if|import|in|instanceof|let|new|null|of|return|static|super|switch|this|throw|true|try|typeof|var|void|while|yield|interface|type|enum|implements|public|private|protected";
    else if (language == "java" || language == "csharp")
        words = "abstract|boolean|bool|break|byte|case|catch|char|class|const|continue|default|do|double|else|enum|extends|false|final|finally|float|for|if|implements|import|instanceof|int|interface|long|namespace|new|null|package|private|protected|public|return|short|static|strictfp|super|switch|this|throw|throws|true|try|var|void|volatile|while|using";
    else if (language == "rust")
        words = "as|async|await|break|const|continue|crate|dyn|else|enum|extern|false|fn|for|if|impl|in|let|loop|match|mod|move|mut|pub|ref|return|self|static|struct|super|trait|true|type|unsafe|use|where|while";
    else if (language == "go")
        words = "break|case|chan|const|continue|default|defer|else|fallthrough|for|func|go|goto|if|import|interface|map|package|range|return|select|struct|switch|type|var|true|false|nil";
    else if (language == "shell")
        words = "if|then|else|elif|fi|for|while|do|done|case|esac|function|in|export|local|readonly|return|source";
    else if (language == "css")
        words = "important|inherit|initial|unset|none|auto|solid|relative|absolute|fixed|flex|grid";
    if (!words.isEmpty())
        rules.append({QRegularExpression("\\b(" + words + ")\\b"), keywordFormat});
    rules.append({QRegularExpression("\\b[0-9]+(\\.[0-9]+)?([eE][+-]?[0-9]+)?\\b"), numberFormat});
    rules.append({QRegularExpression("\"([^\"\\\\]|\\\\.)*\"|'([^'\\\\]|\\\\.)*'"), stringFormat});
    if (language == "json")
        rules.append({QRegularExpression("\"([^\"\\\\]|\\\\.)*\"(?=\\s*:)"), keyFormat});
    else if (language == "html")
        rules.append({QRegularExpression("</?[A-Za-z][A-Za-z0-9:-]*|/?>"), tagFormat});
    else
        rules.append({QRegularExpression("\\b[A-Za-z_][A-Za-z0-9_]*(?=\\s*\\()"), functionFormat});
    rehighlight();
}

void SyntaxHighlighter::highlightBlock(const QString &text) {
    for (const Rule &rule : rules) {
        auto matches = rule.pattern.globalMatch(text);
        while (matches.hasNext()) {
            const auto match = matches.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }
    if (language == "plain" || language == "json" || language == "html") return;
    const QString token = language == "python" || language == "shell" ? "#" : "//";
    const int start = text.indexOf(token);
    if (start >= 0) setFormat(start, text.size() - start, commentFormat);
}

} // namespace crux
