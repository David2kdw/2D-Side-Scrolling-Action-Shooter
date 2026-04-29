#pragma once

// This code is from A1

// Unique identifier for all entities
class Entity
{
    unsigned int m_id;
    static unsigned int id_count;   // defaults to 0 (invalid), need to init 1
    
    explicit Entity(bool allocate_id)
        : m_id(allocate_id ? id_count++ : 0)
    {
    }

public:

    Entity()
    {
        // ensure that each entity gets a unique ID
        m_id = id_count++; // assign and increment
    }

    /*
    Entity(Entity& e)
    {
        m_id = e.m_id;
    }
    */

    ~Entity()
    {
    }

    static Entity invalid()
    {
        return Entity(false);
    }

    bool is_valid() const { return m_id != 0; }

    operator unsigned int() const { return m_id; } // enables automatic casting to int

    unsigned int id() const { return m_id; }

    friend bool operator==(const Entity& lhs, const Entity& rhs) { return lhs.m_id == rhs.m_id; }
    friend bool operator!=(const Entity& lhs, const Entity& rhs) { return lhs.m_id != rhs.m_id; }
};
