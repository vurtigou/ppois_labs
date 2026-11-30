#include "GameLevel.h"

#include "LevelZone.h"
#include "exceptions.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <queue>
#include <utility>

namespace gamedev {
namespace {

using Distances = std::map<std::string, double>;
using PreviousZones = std::map<std::string, std::string>;
using Visit = std::pair<double, std::string>;
using Frontier = std::priority_queue<Visit, std::vector<Visit>, std::greater<>>;

void relax(const ZoneConnection& edge, double departure, Distances& distances, PreviousZones& previous, Frontier& queue)
{
    const auto& to = edge.destination().id();
    const auto time = departure + edge.travelMinutes();
    const auto current = distances.find(to);
    if (!std::isfinite(time) || (current != distances.end() && current->second <= time)) {
        return;
    }
    distances.insert_or_assign(to, time);
    previous.insert_or_assign(to, edge.source().id());
    queue.emplace(time, to);
}

std::vector<std::string> restoreRoute(const std::string& start, const std::string& end, const PreviousZones& previous)
{
    std::vector<std::string> route;
    for (auto zone = end; zone != start; zone = previous.at(zone)) {
        route.push_back(zone);
    }
    route.push_back(start);
    std::ranges::reverse(route);
    return route;
}

} // namespace

GameLevel::GameLevel(std::string id,
                     std::string name,
                     std::shared_ptr<Scene> scene,
                     std::string entryZoneId,
                     std::string exitZoneId,
                     bool mandatory)
    : id_(std::move(id)),
      name_(std::move(name)),
      scene_(std::move(scene)),
      entryZoneId_(std::move(entryZoneId)),
      exitZoneId_(std::move(exitZoneId)),
      mandatory_(mandatory)
{
    if (id_.empty() || name_.empty() || !scene_ || entryZoneId_.empty() || exitZoneId_.empty()) {
        throw ProjectConflictError("A level requires an identity, a scene and entry and exit zones");
    }
}

GameLevel::GameLevel(GameLevel&&) noexcept = default;

const std::string& GameLevel::id() const noexcept { return id_; }

const std::string& GameLevel::name() const noexcept { return name_; }

Scene& GameLevel::scene() noexcept { return *scene_; }

const Scene& GameLevel::scene() const noexcept { return *scene_; }

const std::string& GameLevel::entryZoneId() const noexcept { return entryZoneId_; }

const std::string& GameLevel::exitZoneId() const noexcept { return exitZoneId_; }

bool GameLevel::mandatory() const noexcept { return mandatory_; }

const std::map<std::string, std::shared_ptr<LevelZone>>& GameLevel::zones() const noexcept { return zones_; }

const std::vector<ZoneConnection>& GameLevel::connections() const noexcept { return connections_; }

std::shared_ptr<LevelZone> GameLevel::registerZone(const LevelZone& zone)
{
    const auto id = zone.id();
    if (zones_.contains(id)) {
        throw ProjectConflictError("The zone ID is already registered in this level");
    }
    auto inserted = std::make_shared<LevelZone>(zone);
    zones_.emplace(id, inserted);
    return inserted;
}

void GameLevel::connectZones(
    const LevelZone& source, const LevelZone& destination, double travelMinutes, std::optional<std::string> requiredFlag)
{
    const auto from = zones_.find(source.id());
    const auto to = zones_.find(destination.id());
    if (from == zones_.end() || from->second.get() != &source || to == zones_.end() || to->second.get() != &destination) {
        throw ProjectConflictError("Both connection endpoints must be zones owned by this level");
    }
    const auto sameDirection = [&](const ZoneConnection& connection) {
        return &connection.source() == &source && &connection.destination() == &destination;
    };
    if (std::ranges::any_of(connections_, sameDirection)) {
        throw ProjectConflictError("This directional connection already exists");
    }
    connections_.emplace_back(from->second, to->second, travelMinutes, std::move(requiredFlag));
}

GameLevel::Route GameLevel::shortestRoute(
    const std::string& startId, const std::string& endId, const std::set<std::string>& flags) const
{
    requireZone(startId);
    requireZone(endId);
    const auto graph = accessibleConnections(flags);
    Distances distances{{startId, 0.0}};
    PreviousZones previous;
    Frontier queue;
    queue.emplace(0.0, startId);
    while (!queue.empty()) {
        const auto [departure, zone] = queue.top();
        queue.pop();
        if (zone == endId) {
            return {restoreRoute(startId, endId, previous), departure};
        }
        if (departure == distances.at(zone)) {
            for (const auto* edge : graph.at(zone)) {
                relax(*edge, departure, distances, previous, queue);
            }
        }
    }
    throw UnreachableZoneError("No route in level " + id_ + " from " + startId + " to " + endId);
}

std::vector<std::string> GameLevel::findUnreachableZones(const std::set<std::string>& flags) const
{
    requireZone(entryZoneId_);
    const auto visited = reachableZones(accessibleConnections(flags));
    std::vector<std::string> unreachable;
    for (const auto& zone : zones_) {
        if (!visited.contains(zone.first)) {
            unreachable.push_back(zone.first);
        }
    }
    return unreachable;
}

std::vector<ZoneConnection> GameLevel::findCriticalConnections(const std::set<std::string>& flags) const
{
    requireZone(entryZoneId_);
    requireZone(exitZoneId_);
    const auto graph = accessibleConnections(flags);
    std::vector<ZoneConnection> critical;
    if (!reachableZones(graph).contains(exitZoneId_)) {
        return critical;
    }
    for (const auto& connection : connections_) {
        if (connection.allowsTraversal(flags) && !reachableZones(graph, &connection).contains(exitZoneId_)) {
            critical.push_back(connection);
        }
    }
    return critical;
}

void GameLevel::requireZone(const std::string& zoneId) const
{
    if (!zones_.contains(zoneId)) {
        throw UnreachableZoneError("Level " + id_ + " has no registered zone " + zoneId);
    }
}

GameLevel::Adjacency GameLevel::accessibleConnections(const std::set<std::string>& flags) const
{
    Adjacency result;
    for (const auto& zone : zones_) {
        result.try_emplace(zone.first);
    }
    for (const auto& connection : connections_) {
        if (connection.allowsTraversal(flags)) {
            result.at(connection.source().id()).push_back(&connection);
        }
    }
    return result;
}

std::set<std::string> GameLevel::reachableZones(const Adjacency& graph, const ZoneConnection* excluded) const
{
    std::set<std::string> visited{entryZoneId_};
    std::vector<const std::string*> queue{&entryZoneId_};
    for (std::size_t index = 0; index < queue.size(); ++index) {
        for (const auto* edge : graph.at(*queue[index])) {
            const auto& zone = edge->destination().id();
            if (edge != excluded && visited.insert(zone).second) {
                queue.push_back(&zone);
            }
        }
    }
    return visited;
}

} // namespace gamedev
