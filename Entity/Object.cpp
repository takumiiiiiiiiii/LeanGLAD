#include "Object.h"

Object::Object(const Transform& initialTransform)
    : transform(initialTransform),
      active(true)
{
}

Transform& Object::GetTransform()
{
    return transform;
}

const Transform& Object::GetTransform() const
{
    return transform;
}

void Object::SetActive(bool isActive)
{
    active = isActive;
}


bool Object::IsActive() const
{
    return active;
}

void Object::Update(float)
{
}

void Object::Draw(Shader&)
{
}

AABB Object::GetAABB() const
{
    return BuildAABB();
}

bool Object::CheckEnter(const AABB& other) const
{
    return GetAABB().Intersects(other);
}

AABB Object::BuildAABB() const
{
    AABB bounds;
    bounds.Set(transform.GetPosition(), transform.GetScale());
    return bounds;
}
