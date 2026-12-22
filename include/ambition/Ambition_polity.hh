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
 * Header file for Ambition::Polity.
 */

#pragma once

#include <boost/serialization/deque.hpp>
#include <boost/serialization/map.hpp>
#include <boost/serialization/set.hpp>
#include <deque>
#include <map>
#include <memory>
#include <set>
#include <vector>

#include "Ambition_entity.hh"
#include "Ambition_time.hh"
#include "Ambition_serialisation.hh"
#include "boost-macros.hh"

class Nation;
class NationBase;
class UnitCaravan;


namespace Ambition {

namespace Coordinates {
struct Rectangle;
}


class Polity : public Entity {
public:
  const short _7kaaRecordNumber;

  Polity(
    const unsigned long long recordNumber,
    const short _7kaaRecordNumber
  );

  static std::shared_ptr<Polity> create(
    const short _7kaaRecordNumber
  );

  static std::shared_ptr<Polity> findBy7kaaRecordNumber(
    const short _7kaaRecordNumber
  );

  static std::shared_ptr<Polity> getBy7kaaRecordNumber(
    const short _7kaaRecordNumber
  );

  bool active(
  ) const;

  bool canHireCaravan(
  ) const;

  void dissolve(
    Time::Stamp stamp
  );

  void cloneCaravan(
    const UnitCaravan* _7kaaCaravan
  );

  short findNearest7kaaMarket(
    const Coordinates::Rectangle& location
  ) const;

  std::vector<short> idleCaravans(
  ) const;

  unsigned long int nonSpyGeneralCount(
  ) const;

  void processIdleCaravan(
    UnitCaravan* _7kaaCaravan
  );

  void replaceCaravan(
    UnitCaravan* _7kaaCaravan
  );

  /** Whether a caravan is about to be replaced by a clone. */
  bool caravanRetiring(
    const short _7kaaRecordNumber
  ) const;

  /**
   * Forget what is noted for a record number, as 7kaa gives those of lost
   * caravans to new ones.
   */
  void caravanHired(
    const short _7kaaRecordNumber
  );

  /** Start counting anew how often a caravan has not traded. */
  void caravanRouteChanged(
    const short _7kaaRecordNumber
  );

  void caravanVisitedStop(
    const short _7kaaRecordNumber,
    const bool traded
  );

  /**
   * Whether a caravan has been to so many stops in a row without trading that
   * its route needs a change.
   */
  bool caravanEmpty(
    const short _7kaaRecordNumber
  ) const;

  /** These caravans, in the order of their record numbers. */
  std::vector<short> emptyCaravans(
  );

  int researchTarget(
  ) const;

  void setResearchTarget(
    const int target
  );

protected:
  /**
   * How many stops in a row a caravan has left with the goods it came with, by
   * its 7kaa record number.
   */
  std::map<short, int> _7kaaCaravanStopsWithoutTrade;
  std::deque<short> _7kaaCaravansToCloneRecordNumbers;
  std::set<short> _7kaaCaravansToRetireRecordNumbers;
  Time::Stamp dissolvedAt;
  int _researchTarget {0};

protected:
  friend class boost::serialization::access;

  /** To be used only by Boost serialisation. */
  Polity() :
    Entity(),
    _7kaaRecordNumber()
  { }

  template<class Archive>
  void serialize(
    Archive& archive,
    const unsigned int version
  ) {
    Serialisation::enforceVersion(this, "Polity", version);

    archive & boost::serialization::make_nvp(
      "entity",
      boost::serialization::base_object<Entity>(*this)
    );
    archive & BOOST_SERIALIZATION_NVP_CONST(_7kaaRecordNumber);
    archive & BOOST_SERIALIZATION_NVP(dissolvedAt);
    archive & BOOST_SERIALIZATION_NVP(_researchTarget);
    if (version >= 1) {
      archive & BOOST_SERIALIZATION_NVP(_7kaaCaravansToCloneRecordNumbers);
      archive & BOOST_SERIALIZATION_NVP(_7kaaCaravansToRetireRecordNumbers);
    }
    if (version >= 2) {
      archive & BOOST_SERIALIZATION_NVP(_7kaaCaravanStopsWithoutTrade);
    }
  }
};

} // namespace Ambition

BOOST_CLASS_VERSION(Ambition::Polity, 2)
