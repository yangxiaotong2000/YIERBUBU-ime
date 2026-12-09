#include "PinyinEngine.h"

#include <algorithm>
#include <cwctype>
#include <map>

namespace {

const std::map<std::wstring, std::vector<std::wstring>>& Lexicon() {
    static const std::map<std::wstring, std::vector<std::wstring>> kLex = {
        {L"nihao", {L"你好", L"尼好"}},
        {L"shenme", {L"什么"}},
        {L"xiexie", {L"谢谢"}},
        {L"jintian", {L"今天"}},
        {L"mingtian", {L"明天"}},
        {L"women", {L"我们"}},
        {L"shurufa", {L"输入法"}},
        {L"leisi", {L"类似", L"累死", L"雷斯", L"蕾丝"}},
        {L"leisizhege", {L"类似这个"}},
        {L"zhege", {L"这个"}},
        {L"nage", {L"那个"}},
        {L"keyi", {L"可以"}},
        {L"buhao", {L"不好"}},
        {L"zaoshang", {L"早上"}},
        {L"wanshang", {L"晚上"}},
        {L"gongzuo", {L"工作"}},
        {L"kaixin", {L"开心"}},
        {L"beijing", {L"北京"}},
        {L"shanghai", {L"上海"}},
        {L"woai", {L"我爱"}},
        {L"ni", {L"你", L"呢", L"尼"}},
        {L"wo", {L"我"}},
        {L"ta", {L"他", L"她", L"它"}},
        {L"shi", {L"是", L"事", L"十", L"时"}},
        {L"de", {L"的", L"得", L"地"}},
        {L"le", {L"了", L"乐"}},
        {L"hao", {L"好", L"号"}},
        {L"ma", {L"吗", L"妈", L"马"}},
        {L"bu", {L"不", L"步"}},
        {L"hen", {L"很"}},
        {L"zai", {L"在", L"再"}},
        {L"you", {L"有", L"又"}},
        {L"yi", {L"一", L"以", L"已"}},
        {L"ge", {L"个", L"各"}},
        {L"ren", {L"人"}},
        {L"men", {L"们"}},
        {L"shen", {L"什", L"身", L"深"}},
        {L"me", {L"么"}},
        {L"jin", {L"进", L"金", L"今"}},
        {L"tian", {L"天", L"田"}},
        {L"jian", {L"见", L"间", L"件"}},
        {L"lei", {L"累", L"雷", L"类", L"蕾"}},
        {L"si", {L"四", L"死", L"思", L"似"}},
        {L"zhe", {L"这", L"着", L"者"}},
        {L"a", {L"啊", L"阿"}},
        {L"ai", {L"爱", L"哎"}},
        {L"bei", {L"北", L"被"}},
        {L"jing", {L"京", L"经", L"静"}},
        {L"shang", {L"上", L"商"}},
        {L"hai", {L"还", L"海"}},
        {L"zhong", {L"中", L"种"}},
        {L"guo", {L"国", L"过"}},
        {L"da", {L"大", L"打"}},
        {L"xiao", {L"小", L"笑"}},
        {L"lai", {L"来"}},
        {L"qu", {L"去"}},
        {L"kan", {L"看"}},
        {L"shuo", {L"说"}},
        {L"hui", {L"会", L"回"}},
        {L"neng", {L"能"}},
        {L"yao", {L"要"}},
        {L"xiang", {L"想", L"向", L"像"}},
        {L"zuo", {L"做", L"作", L"坐"}},
        {L"dui", {L"对"}},
        {L"mei", {L"没", L"每", L"美"}},
        {L"youxi", {L"游戏"}},
        {L"diannao", {L"电脑"}},
        {L"shu", {L"书", L"树", L"数"}},
        {L"ru", {L"入", L"如"}},
        {L"fa", {L"法", L"发"}},
        {L"zhongwen", {L"中文"}},
        {L"yingwen", {L"英文"}},
        {L"pinyin", {L"拼音"}},
        {L"ceshi", {L"测试"}},
        {L"wancheng", {L"完成"}},
        {L"xiwang", {L"希望"}},
        {L"chenggong", {L"成功"}},
        {L"xihuan", {L"喜欢"}},
        {L"pengyou", {L"朋友"}},
        {L"xuexi", {L"学习"}},
        {L"gongsi", {L"公司"}},
        {L"dianhua", {L"电话"}},
        {L"shijian", {L"时间", L"事件"}},
        {L"difang", {L"地方"}},
        {L"wenti", {L"问题"}},
        {L"bangzhu", {L"帮助"}},
        {L"xianzai", {L"现在"}},
        {L"yijing", {L"已经"}},
        {L"zenme", {L"怎么"}},
        {L"weishenme", {L"为什么"}},
        {L"yinwei", {L"因为"}},
        {L"suoyi", {L"所以"}},
        {L"ruguo", {L"如果"}},
        {L"danshi", {L"但是"}},
        {L"ranhou", {L"然后"}},
        {L"yixia", {L"一下"}},
        {L"yidian", {L"一点"}},
        {L"feichang", {L"非常"}},
        {L"zhidao", {L"知道"}},
        {L"juede", {L"觉得"}},
        {L"mingbai", {L"明白"}},
        {L"qing", {L"请", L"清", L"轻"}},
        {L"wen", {L"问", L"文", L"闻"}},
        {L"ti", {L"题", L"提", L"体"}},
    };
    return kLex;
}

std::wstring LongestPrefixMatch(const std::wstring& raw) {
    const auto& lex = Lexicon();
    std::wstring best;
    for (const auto& [py, _] : lex) {
        if (raw.size() >= py.size() && raw.compare(0, py.size(), py) == 0) {
            if (py.size() > best.size()) best = py;
        }
    }
    return best;
}

} // namespace

void PinyinEngine::Clear() {
    preedit_.clear();
    candidates_.clear();
    last_commit_.clear();
}

bool PinyinEngine::PushLetter(wchar_t ch) {
    ch = static_cast<wchar_t>(towlower(ch));
    if (ch < L'a' || ch > L'z') return false;
    if (preedit_.size() >= 32) return true;
    preedit_.push_back(ch);
    RefreshCandidates();
    return true;
}

bool PinyinEngine::Backspace() {
    if (preedit_.empty()) return false;
    preedit_.pop_back();
    RefreshCandidates();
    return true;
}

bool PinyinEngine::Select(size_t index) {
    if (preedit_.empty()) return false;
    RefreshCandidates();
    if (candidates_.empty()) {
        last_commit_ = preedit_;
        preedit_.clear();
        candidates_.clear();
        return true;
    }
    if (index >= candidates_.size()) index = 0;
    last_commit_ = candidates_[index];

    // 若整词匹配则清空；否则尝试消费最长前缀后继续组字。
    const auto& lex = Lexicon();
    auto it = lex.find(preedit_);
    if (it != lex.end()) {
        preedit_.clear();
        candidates_.clear();
        return true;
    }
    const std::wstring prefix = LongestPrefixMatch(preedit_);
    if (!prefix.empty() && prefix.size() < preedit_.size()) {
        preedit_ = preedit_.substr(prefix.size());
        RefreshCandidates();
    } else {
        preedit_.clear();
        candidates_.clear();
    }
    return true;
}

bool PinyinEngine::ConfirmFirst() {
    return Select(0);
}

bool PinyinEngine::Escape() {
    if (preedit_.empty() && candidates_.empty()) return false;
    Clear();
    return true;
}

void PinyinEngine::RefreshCandidates() {
    candidates_.clear();
    if (preedit_.empty()) return;

    const auto& lex = Lexicon();
    auto exact = lex.find(preedit_);
    if (exact != lex.end()) {
        candidates_ = exact->second;
        return;
    }

    // 前缀匹配：收集以当前 preedit 开头的词条首字/词
    std::vector<std::wstring> hits;
    for (const auto& [py, words] : lex) {
        if (py.size() >= preedit_.size() && py.compare(0, preedit_.size(), preedit_) == 0) {
            if (!words.empty()) hits.push_back(words.front());
        }
    }
    // 也加入最长可切音节的候选
    const std::wstring prefix = LongestPrefixMatch(preedit_);
    if (!prefix.empty()) {
        auto it = lex.find(prefix);
        if (it != lex.end()) {
            for (const auto& w : it->second) hits.push_back(w);
        }
    }

    // 去重保序
    for (const auto& w : hits) {
        if (std::find(candidates_.begin(), candidates_.end(), w) == candidates_.end()) {
            candidates_.push_back(w);
        }
        if (candidates_.size() >= 9) break;
    }
    if (candidates_.empty()) candidates_.push_back(preedit_);
}
