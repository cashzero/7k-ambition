/*
 * Seven Kingdoms: Ambition
 *
 * Copyright 2025–26 Tim Sviridov
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

/**
 * @file
 *
 * Header file for Ambition::Building.
 */

#pragma once

#include <boost/serialization/vector.hpp>
#include <memory>
#include <vector>

#include "Ambition_coordinates.hh"
#include "Ambition_entity.hh"
#include "Ambition_serialisation.hh"
#include "Ambition_time.hh"
#include "Ambition_unit.hh"
#include "boost-macros.hh"


class FirmCamp;


namespace Ambition {

class Building : public Entity {
public:
  enum class _7kaaType {
    Firm,
    Town,
  };

  struct ProductionRequest {
    char _7kaaRaceId;
    int _7kaaSkillId;
    unsigned int amount;

    template<class Archive>
    void serialize(
      Archive& archive,
      const unsigned int version
    ) {
      archive & BOOST_SERIALIZATION_NVP(_7kaaRaceId);
      archive & BOOST_SERIALIZATION_NVP(_7kaaSkillId);
      archive & BOOST_SERIALIZATION_NVP(amount);
    }
  };

  Building(
    const unsigned long long recordNumber,
    const _7kaaType type,
    const short _7kaaRecordNumber,
    const Time::Stamp erected
  );

  const short _7kaaRecordNumber;
  const Time::Stamp erected;
  const _7kaaType type;

  static std::shared_ptr<Building> create(
    const _7kaaType type,
    const short _7kaaRecordNumber,
    const Time::Stamp erected
  );

  static std::shared_ptr<Building> findBy7kaaFirm(
    const Firm* _7kaaFirm
  );
  static std::shared_ptr<Building> findBy7kaaFirmRecordNumber(
    const short _7kaaFirmRecordNumber
  );
  static std::shared_ptr<Building> findBy7kaaTown(
    const Town* _7kaaTown
  );
  static std::shared_ptr<Building> findBy7kaaTownRecordNumber(
    const short _7kaaTownRecordNumber
  );

  static std::shared_ptr<Building> getBy7kaaFirm(
    const Firm* _7kaaFirm
  );
  static std::shared_ptr<Building> getBy7kaaFirmRecordNumber(
    int _7kaaFirmRecordNumber
  );
  static std::shared_ptr<Building> getBy7kaaTown(
    const Town* _7kaaTown
  );
  static std::shared_ptr<Building> getBy7kaaTownRecordNumber(
    const int _7kaaTownRecordNumber
  );

  /**
   * The General or King who left a Fort of the same nation that now has no
   * commander, and who can be told to return to it.
   *
   * A former commander who has not taken over another Fort since then still
   * belongs to this one, so there can be several.  The last one to leave comes
   * first.  As that is not saved, in a loaded game it is one from the last
   * patrol, and then the one with the most leadership.
   *
   * @return Null if the Fort has a commander, or if nobody left it.
   */
  static ::Unit* absentCommander(
    FirmCamp* _7kaaFort
  );

  /** Remember that a commander has just left a Fort. */
  static void commanderLeft(
    const FirmCamp* _7kaaFort,
    const short _7kaaUnitRecordNumber
  );

  /** Forget who left, such as when another game starts. */
  static void resetCommandersLeft(
  );

  static std::vector<int> countLinks(
    const short targetNation7kaaRecordNumber,
    const int targetFirmId,
    const Coordinates::Rectangle& target
  );

  bool canProduce(
    const char _7kaaRaceId,
    const int _7kaaSkillId
  ) const;

  void clearRallyPoint(
  );

  void clearTrainingQueue(
  );

  bool currentlyProducing(
  ) const;

  void dequeueTraining(
    const ProductionRequest& request
  );

  void destroy(
    Time::Stamp stamp
  );

  bool destroyed(
  ) const;

  void drawProductionQueueTotals(
    const int refreshFlag,
    const int doneButtonRight,
    const int top,
    const int bottom
  ) const;

  void drawRallyButton(
  ) const;

  void drawRallyPoint(
  ) const;

  unsigned int enqueuedProductionCount(
    const short _7kaaSkillId
  ) const;

  void enqueueProduction(
    const ProductionRequest& request,
    const unsigned long long int order
  );

  Coordinates::Point getRallyLocation(
  ) const;

  bool mainMenuActive(
  );

  void migrate7kaaQueue(
  );

  void processProductionQueue(
  );

  void produce(
    const char _7kaaRaceId,
    const int _7kaaSkillId
  );

  void productionAccepted(
    const int _7kaaRaceId,
    const int _7kaaSkillId
  );

  bool rallyPointEnabled(
  ) const;

  void sendUnitsToRallyPoint(
    std::vector<short> _7kaaUnitRecordNumbers
  ) const;

  void toggleRallyPoint(
    const Unit::Waypoint& waypoint
  );

protected:
  struct Underlying7kaaObject;

  Time::Stamp destroyedAt;
  std::vector<ProductionRequest> productionQueue;
  Unit::Waypoint rally;

  Underlying7kaaObject underlying7kaaObject(
  ) const;

  const Coordinates::Rectangle underlying7kaaObjectRectangle(
  ) const;

protected:
  friend class boost::serialization::access;

  /** To be used only by Boost serialisation. */
  Building() :
    Entity(),
    _7kaaRecordNumber(),
    erected(),
    type()
  { }

  template<class Archive>
  void serialize(
    Archive& archive,
    const unsigned int version
  ) {
    Serialisation::enforceVersion(this, "Building", version);

    archive & boost::serialization::make_nvp(
      "entity",
      boost::serialization::base_object<Entity>(*this)
    );
    archive & BOOST_SERIALIZATION_NVP_CONST(_7kaaRecordNumber);
    archive & BOOST_SERIALIZATION_NVP(destroyedAt);
    archive & BOOST_SERIALIZATION_NVP_CONST(erected);
    archive & BOOST_SERIALIZATION_NVP(rally);
    if (version < 2) {
      /* Align all rally points to the centres of 7kaa tiles. */
      constexpr auto VERSION_2_SCALING_FACTOR = 16;
      rally.point.x -= rally.point.x % VERSION_2_SCALING_FACTOR;
      rally.point.y -= rally.point.y % VERSION_2_SCALING_FACTOR;
    }
    if (version < 1) {
      archive & boost::serialization::make_nvp("trainingQueue", productionQueue);
    } else {
      archive & BOOST_SERIALIZATION_NVP(productionQueue);
    }
    archive & BOOST_SERIALIZATION_NVP_CONST(type);
  }
};


void setOrClearRallyPoint(
  const Coordinates::_7kaaCoordinates _7kaaCoordinates,
  const bool allowAction
);

} // namespace Ambition

BOOST_CLASS_VERSION(Ambition::Building, 2)
