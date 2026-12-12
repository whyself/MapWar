#include "GameWorld.h"
#include <algorithm>
#include <array>

namespace
{
constexpr std::array relicPool{Relic::Blood, Relic::Echo,    Relic::Gale,  Relic::Rime, Relic::Harvest,
                               Relic::Seal,  Relic::Eclipse, Relic::Orbit, Relic::Wake};
bool isBaseSkillUnlock(CardEffect effect)
{
    switch (effect)
    {
    case CardEffect::UnlockLifesteal:
    case CardEffect::UnlockRetribution:
    case CardEffect::UnlockPoison:
    case CardEffect::UnlockExplosion:
    case CardEffect::UnlockDash:
        return true;
    default:
        return false;
    }
}

} // namespace

void GameWorld::createBaseSkillUpgradeChoices()
{
    m_pendingSkillOptions.clear();
    auto pool = SkillSystem::basePool(m_skills);
    std::vector<SkillCard> unlockCards;
    std::vector<SkillCard> enhancementCards;
    for (const SkillCard &card : pool)
    {
        (isBaseSkillUnlock(card.effect) ? unlockCards : enhancementCards).push_back(card);
    }

    std::set<CardEffect> currentlyLocked;
    for (const SkillCard &card : unlockCards)
        currentlyLocked.insert(card.effect);
    for (auto offered = m_unlockCardsOfferedInCycle.begin(); offered != m_unlockCardsOfferedInCycle.end();)
    {
        if (currentlyLocked.count(*offered) == 0)
            offered = m_unlockCardsOfferedInCycle.erase(offered);
        else
            ++offered;
    }
    if (!currentlyLocked.empty() &&
        std::all_of(currentlyLocked.begin(), currentlyLocked.end(),
                    [this](CardEffect effect) { return m_unlockCardsOfferedInCycle.count(effect) != 0; }))
    {
        m_unlockCardsOfferedInCycle.clear();
    }

    std::shuffle(unlockCards.begin(), unlockCards.end(), m_rng);
    std::shuffle(enhancementCards.begin(), enhancementCards.end(), m_rng);
    const auto appendUntilFull = [this](const std::vector<SkillCard> &cards, bool unseenOnly) {
        for (const SkillCard &card : cards)
        {
            if (m_pendingSkillOptions.size() >= 3)
                break;
            const bool alreadyOffered = m_unlockCardsOfferedInCycle.count(card.effect) != 0;
            if (unseenOnly != !alreadyOffered)
                continue;
            m_pendingSkillOptions.push_back(card);
        }
    };
    // Opening offers cover the five bases. After that, preserve room for
    // specializing a build even when the player declines a particular unlock.
    if (m_playerLevel > 1 && !enhancementCards.empty())
    {
        m_pendingSkillOptions.push_back(enhancementCards.back());
        enhancementCards.pop_back();
    }
    appendUntilFull(unlockCards, true);
    appendUntilFull(unlockCards, false);
    for (const SkillCard &card : enhancementCards)
    {
        if (m_pendingSkillOptions.size() >= 3)
            break;
        m_pendingSkillOptions.push_back(card);
    }
    for (const SkillCard &card : m_pendingSkillOptions)
    {
        if (isBaseSkillUnlock(card.effect))
            m_unlockCardsOfferedInCycle.insert(card.effect);
    }
    for (SkillCard &card : m_pendingSkillOptions)
    {
        card.id = m_nextSkillOptionId++;
    }
    m_upgradeChoicePending = !m_pendingSkillOptions.empty();
}

bool GameWorld::evolutionRound() const
{
    return m_upgradeChoicePending && m_evolutionRound;
}

void GameWorld::offerRelics()
{
    std::vector<Relic> pool;
    for (auto r : relicPool)
        if (!m_night.has(r))
            pool.push_back(r);
    std::shuffle(pool.begin(), pool.end(), m_rng);
    m_pendingSkillOptions.clear();
    for (auto r : pool)
    {
        SkillCard card;
        card.id = m_nextSkillOptionId++;
        card.relic = r;
        m_pendingSkillOptions.push_back(card);
        if (m_pendingSkillOptions.size() == 3)
            break;
    }
    m_upgradeChoicePending = !m_pendingSkillOptions.empty();
}

void GameWorld::createSkillUpgradeChoices()
{
    m_evolutionRound = false;
    if (m_playerLevel % 20 == 15)
    {
        offerRelics();
        return;
    }
    auto pool = SkillSystem::evolutionPool(m_skills);
    if ((m_playerLevel == 10 || m_playerLevel == 30 || m_playerLevel == 60) && !pool.empty())
        ++m_night.evolutionCredits;
    if (!m_night.evolutionCredits || pool.empty())
    {
        createBaseSkillUpgradeChoices();
        return;
    }
    m_evolutionRound = true;
    m_pendingSkillOptions.clear();
    for (auto card : pool)
    {
        if (!card.selectable)
        {
            // Picking the prerequisite defers this evolution to the next ordinary draw.
            card.effect = card.effect == CardEffect::EvolvePiercingLance    ? CardEffect::UnlockDash
                          : card.effect == CardEffect::EvolveArtIsExplosion ? CardEffect::UnlockExplosion
                                                                            : CardEffect::UnlockPoison;
            card.selectable = true;
            card.isEvolution = false;
        }
        card.id = m_nextSkillOptionId++;
        m_pendingSkillOptions.push_back(card);
    }
    m_upgradeChoicePending = true;
}

bool GameWorld::canRedraw() const
{
    if (m_victory || m_playerDead || !m_upgradeChoicePending || m_evolutionRound || m_night.redraws <= 0 ||
        m_pendingSkillOptions.empty())
        return false;
    if (m_pendingSkillOptions.front().relic != Relic::None)
        return true;
    return SkillSystem::basePool(m_skills).size() > m_pendingSkillOptions.size();
}

bool GameWorld::redraw()
{
    if (!canRedraw())
        return false;
    const auto previous = m_pendingSkillOptions;
    auto offered = [&](const SkillCard &card) {
        return std::any_of(previous.begin(), previous.end(),
                           [&](auto &v) { return card.relic == v.relic && card.effect == v.effect; });
    };
    std::vector<SkillCard> pool;
    if (previous.front().relic != Relic::None)
    {
        for (auto r : relicPool)
        {
            if (!m_night.has(r))
            {
                SkillCard card;
                card.relic = r;
                pool.push_back(card);
            }
        }
    }
    else
        pool = SkillSystem::basePool(m_skills);
    std::shuffle(pool.begin(), pool.end(), m_rng);
    std::stable_partition(pool.begin(), pool.end(), [&](const SkillCard &c) { return !offered(c); });
    if (pool.size() < 3 || offered(pool.front()))
        return false;
    pool.resize(3);
    for (auto &card : pool)
        card.id = m_nextSkillOptionId++;
    m_pendingSkillOptions = std::move(pool);
    --m_night.redraws;
    return true;
}

void GameWorld::settleChoice()
{
    m_pendingSkillOptions.clear();
    m_upgradeChoicePending = false;
    m_evolutionRound = false;
    if (m_openingDrawsRemaining > 0)
    {
        --m_openingDrawsRemaining;
        createBaseSkillUpgradeChoices();
    }
    processExperience();
    if (!m_upgradeChoicePending)
    {
        spawnBossForReachedLevel();
        flushPendingEliteWaves();
    }
}

bool GameWorld::chooseSkillUpgrade(int optionId)
{
    if (!m_upgradeChoicePending || m_victory || m_playerDead)
        return false;
    const auto found = std::find_if(m_pendingSkillOptions.begin(), m_pendingSkillOptions.end(),
                                    [&](auto &c) { return c.id == optionId; });
    if (found == m_pendingSkillOptions.end() || !found->selectable)
        return false;
    if (found->relic != Relic::None)
        grantRelic(found->relic);
    else
    {
        if (found->isEvolution)
            --m_night.evolutionCredits;
        applySkillUpgrade(*found);
    }
    settleChoice();
    return true;
}

bool GameWorld::skipSkillUpgrade()
{
    if (!evolutionRound() || m_playerDead || m_victory)
        return false;
    --m_night.evolutionCredits;
    ++m_night.redraws;
    settleChoice();
    return true;
}
