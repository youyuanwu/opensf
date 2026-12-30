// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <thread>

#define CONCURRENTSKIPLIST_TAG 'tlSC'

namespace Data
{
    namespace TStore
    {

#define FastSkipListConcurrentApi() \
        ++numInflightOperations_; \
        KFinally([&] { --numInflightOperations_; })

#define FastSkipListSerialApi() \
        std::int64_t numInFlight = ++numInflightOperations_; \
        ASSERT_IFNOT(numInFlight == 1, "Unexpected number of inflight operations={0}", numInFlight); \
        KFinally([&] { --numInflightOperations_; })

      //
      // This skiplist supports concurrent adds, deletes and updates. Deltes cannot be concurrent. 
      // This is used for differential store component where deletes happen only druing false progress and is always serial
      // With deletes being non-concurrent, traversing the list does not need shared ptrs.

      template<typename TKey, typename TValue>
      class FastSkipList sealed :
          public IDictionary<TKey, TValue>
      {
         K_FORCE_SHARED(FastSkipList)

      public:
         typedef KDelegate<int(/* [in] */ const TKey& KeyOne, /* [in] */ const TKey& KeyTwo)> ComparisonFunctionType;
         typedef KDelegate<TValue(/* [in] */ const TKey& Key, /* [in] */ const TValue& Value)> UpdateFunctionType;
         typedef KDelegate<TValue(/* [in] */ const TKey& Key)> ValueFactoryType;

      private:
         class Node;
         struct SearchResult;
         struct SearchResultForRead;

      public:
         class Enumerator;
         class KeysEnumerator;

      private:
         static const int InvalidLevel = -1;
         static const int BottomLevel = 0;
         static const int DefaultNumberOfLevels = 32;
         static constexpr double DefaultPromotionProbability = 0.5;

      private:
         int numberOfLevels_;
         int topLevel_;
         double promotionProbability_;
         typename Node::SPtr head_ = nullptr;
         typename Node::SPtr tail_ = nullptr;
         typename IComparer<TKey>::SPtr keyComparer_;
         RandomGenerator randomGenerator_;
         mutable std::atomic<std::int64_t> numInflightOperations_;

      public:
         static ktl::StatusCode Create(
            /* [in] */ KAllocator & allocator,
            /* [out] */ SPtr & result)
         {
            ktl::StatusCode status;
            KSharedPtr<IComparer<TKey>> comparer;
            status = DefaultComparer<TKey>::Create(allocator, comparer);
            if (!ktl::status::succeeded(status))
            {
               return status;
            }

            return Create(comparer,
               DefaultNumberOfLevels,
               DefaultPromotionProbability,
               allocator,
               result);
         }

         static ktl::StatusCode Create(
            /* [in] */ KSharedPtr<IComparer<TKey>> const & comparer,
            /* [in] */ KAllocator & allocator,
            /* [out] */ SPtr & result)
         {
            return Create(comparer,
               DefaultNumberOfLevels,
               DefaultPromotionProbability,
               allocator,
               result);
         }

         static ktl::StatusCode Create(
            /* [in] */ KSharedPtr<IComparer<TKey>> const & comparer,
            /* [in] */ std::int32_t numberOfLevels,
            /* [in] */ double promotionProbability,
            /* [in] */ KAllocator & allocator,
            /* [out] */ SPtr & result)
         {
            ktl::StatusCode status;
            SPtr output = _new(CONCURRENTSKIPLIST_TAG, allocator) FastSkipList(comparer, numberOfLevels, promotionProbability, allocator);
            if (!output)
            {
               status = STATUS_INSUFFICIENT_RESOURCES;
               return status;
            }

            status = output->Status();
            if (!ktl::status::succeeded(status))
            {
               return status;
            }

            result = std::move(output);
            return STATUS_SUCCESS;
         }

      private:
         FAILABLE FastSkipList(
            /* [in] */ KSharedPtr<IComparer<TKey>> const & keyComparer,
            /* [in] */ int numberOfLevels,
            /* [in] */ double promotionProbability,
            /* [in] */ KAllocator & allocator)
            : keyComparer_(keyComparer),
            numberOfLevels_(numberOfLevels),
            topLevel_(numberOfLevels - 1),
            promotionProbability_(promotionProbability),
            numInflightOperations_(0)
         {
            ASSERT_IFNOT(numberOfLevels > 0, "Invalid number of levels: {0}", numberOfLevels);
            ASSERT_IFNOT(promotionProbability > 0, "Invalid promotion probability: {0}", promotionProbability);
            ASSERT_IFNOT(promotionProbability < 1, "Invalid promotion probability: {0}", promotionProbability);

            this->head_ = _new(CONCURRENTSKIPLIST_TAG, allocator) Node(Node::NodeType::Head, topLevel_);
            if (!this->head_ || !ktl::status::succeeded(this->head_->Status()))
            {
               this->SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
               return;
            }

            this->tail_ = _new(CONCURRENTSKIPLIST_TAG, allocator) Node(Node::NodeType::Tail, topLevel_);
            if (!this->tail_ || !ktl::status::succeeded(this->tail_->Status()))
            {
               this->SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES);
               return;
            }

            // Always link in bottom up.
            for (int level = 0; level <= topLevel_; level++)
            {
               head_->SetNextNode(level, this->tail_);
            }

            head_->IsInserted = true;
            tail_->IsInserted = true;

         }

      public:
         __declspec(property(get = get_Count)) std::uint32_t Count;
         std::uint32_t get_Count() const override
         {
            FastSkipListConcurrentApi();

            FastSkipList<TKey, TValue>* self = const_cast<FastSkipList<TKey, TValue> *>(this);
            return self->GetCount(BottomLevel);
         }

         __declspec(property(get = get_IsEmpty)) bool IsEmpty;
         bool FastSkipList::get_IsEmpty()
         {
            FastSkipListConcurrentApi();

            return get_Count() == 0;
         }

         void Clear() override
         {
            FastSkipListConcurrentApi();

            for (int level = 0; level <= topLevel_; level++)
            {
               head_->SetNextNode(level, this->tail_);
            }
         }

         bool ContainsKey(/* [in] */ TKey const & key) const override
         {
            FastSkipListConcurrentApi();

            auto searchResult = this->WeakSearchForRead(key);

            // If node is not found, not logically inserted or logically removed, return false.
            if (searchResult.IsFound && searchResult.SearchNode->IsInserted && searchResult.SearchNode->IsDeleted == false)
            {
               return true;
            }

            return false;
         }

         typename Node::SPtr FindNode(/* [in] */ TKey const & key) const
         {
             FastSkipListConcurrentApi();

             auto searchResult = this->WeakSearchForRead(key);
             return searchResult.SearchNode;
         }

         bool TryGetValue(/* [in] */ TKey const & key, /* [out] */ TValue & value) const override
         {
            FastSkipListConcurrentApi();

            auto searchResult = WeakSearchForRead(key);
            if (!searchResult.IsFound)
            {
               return false;
            }

            typename Node::SPtr node = searchResult.SearchNode;
            if (!node->IsInserted || node->IsDeleted)
            {
               return false;
            }

            node->Lock();
            KFinally([&]()
            {
               node->Unlock();
            });
            if (node->IsDeleted)
            {
               return false;
            }

            value = node->Value;
            return true;
         }

         template <typename ValueFactory,
            typename UpdateValueFactory>
            TValue AddOrUpdate(
               /* [in] */ TKey const & key,
               /* [in] */ ValueFactory valueFactory,
               /* [in] */ UpdateValueFactory updateValueFactory)
         {
            FastSkipListConcurrentApi();

            auto nodeUpdateFunc = [&](/* [in] */ typename Node::SPtr & node)
            {
               node->Value = updateValueFactory(key, node->Value);
            };
            return GetOrAddOrUpdate(key, valueFactory, nodeUpdateFunc);
         }

         template <typename UpdateValueFactory>
         TValue AddOrUpdate(
            /* [in] */ TKey const & key,
            /* [in] */ TValue const & value,
            /* [in] */ UpdateValueFactory updateValueFactory)
         {
            FastSkipListConcurrentApi();

            auto valueFactory = [&](TKey const &)
            {
               return value;
            };
            return AddOrUpdate(key, valueFactory, updateValueFactory);
         }

         template <typename ValueFactoryFunc>
         TValue GetOrAdd(
            /* [in] */ TKey const & key,
            /* [in] */ ValueFactoryFunc valueFactory,
            /* [out][optional] */ bool * added = nullptr)
         {
            FastSkipListConcurrentApi();

            auto nodeUpdateFunc = [](/* [in] */ typename Node::SPtr &)
            {
               return;
            };
            return GetOrAddOrUpdate(key, valueFactory, nodeUpdateFunc, added);
         }

         TValue GetOrAdd(
            /* [in] */ TKey const & key,
            /* [in] */ TValue const & value)
         {
            FastSkipListConcurrentApi();

            auto valueFactory = [&](TKey const &)
            {
               return value;
            };
            return GetOrAdd(key, valueFactory);
         }

         bool TryAdd(
            /* [in] */ TKey const & key,
            /* [in] */ TValue const & value)
         {
            FastSkipListConcurrentApi();

            bool added = false;
            auto valueFactory = [&](TKey const &)
            {
               return value;
            };
            GetOrAdd(key, valueFactory, &added);
            return added;
         }

         template <typename ValueEqualFunc>
         bool TryUpdate(
            /* [in] */ TKey const & key,
            /* [in] */ TValue const & newValue,
            /* [in] */ TValue const & comparisonValue,
            /* [in] */ ValueEqualFunc valueEqualFunc)
         {
            FastSkipListConcurrentApi();

            auto searchResult = this->WeakSearch(key);

            typename Node::SPtr nodeToBeUpdated = nullptr;
            if (searchResult.IsFound())
            {
               nodeToBeUpdated = searchResult.GetNodeFound();
            }

            if (searchResult.IsFound() == false || nodeToBeUpdated->IsInserted == false || nodeToBeUpdated->IsDeleted)
            {
               return false;
            }

            nodeToBeUpdated = searchResult.GetNodeFound();
            nodeToBeUpdated->Lock();

            KFinally([&]()
            {
               nodeToBeUpdated->Unlock();
            });
            if (nodeToBeUpdated->IsDeleted)
            {
               return false;
            }

            if (!valueEqualFunc(nodeToBeUpdated->Value, comparisonValue)) {
               return false;
            }

            nodeToBeUpdated->Value = newValue;
            return true;
         }

         bool TryUpdate(
            /* [in] */ TKey const & key,
            /* [in] */ TValue const & newValue,
            /* [in] */ TValue const & comparisonValue)
         {
            FastSkipListConcurrentApi();

            auto valueEqualFunc = [](/* [in] */ TValue const & lhs, /* [in] */ TValue const & rhs)
            {
               return lhs == rhs;
            };
            return TryUpdate(key, newValue, comparisonValue, valueEqualFunc);
         }

         void Update(
            /* [in] */ TKey const & key,
            /* [in] */ TValue const & value)
         {
            FastSkipListConcurrentApi();

            auto searchResult = this->WeakSearch(key);

            typename Node::SPtr nodeToBeUpdated = nullptr;
            if (searchResult.IsFound())
            {
               nodeToBeUpdated = searchResult.GetNodeFound();
            }

            if (searchResult.IsFound() == false || nodeToBeUpdated->IsInserted == false || nodeToBeUpdated->IsDeleted)
            {
               throw ktl::Exception(STATUS_INVALID_PARAMETER_1);
            }

            nodeToBeUpdated = searchResult.GetNodeFound();
            nodeToBeUpdated->Lock();

            KFinally([&]()
            {
               nodeToBeUpdated->Unlock();
            });
            try
            {
               if (nodeToBeUpdated->IsDeleted)
               {
                  throw ktl::Exception(STATUS_INVALID_PARAMETER);
               }

               nodeToBeUpdated->Value = value;
            }
            catch (...)
            {
               throw;
            }
         }

         void Update(
            /* [in] */ TKey const & key,
            /* [in] */ UpdateFunctionType updateFunction)
         {
            FastSkipListConcurrentApi();

            auto searchResult = this->WeakSearch(key);

            typename Node::SPtr nodeToBeUpdated = nullptr;
            if (searchResult.IsFound())
            {
               nodeToBeUpdated = searchResult.GetNodeFound();
            }

            if (searchResult.IsFound() == false || nodeToBeUpdated->IsInserted == false || nodeToBeUpdated->IsDeleted)
            {
               throw ktl::Exception(STATUS_INVALID_PARAMETER);
            }

            nodeToBeUpdated = searchResult.GetNodeFound();
            nodeToBeUpdated->Lock();
            KFinally([&]()
            {
               nodeToBeUpdated->Unlock();
            });
            try
            {
               if (nodeToBeUpdated->IsDeleted)
               {
                  throw ktl::Exception(STATUS_INVALID_PARAMETER);
               }

               auto newValue = updateFunction(key, nodeToBeUpdated->Value);
               nodeToBeUpdated->Value = newValue;
            }
            catch (...)
            {
               throw;
            }
         }

         bool TryRemove(
            /* [in] */ TKey const & key,
            /* [out] */ TValue & value)
         {
            FastSkipListSerialApi();

            // Node to be deleted (if it exists).
            typename Node::SPtr nodeToBeDeleted = nullptr;

            // Indicates whether the node to be deleted is already locked and logically marked as deleted.
            bool isLogicallyDeleted = false;

            // Level at which the to be deleted node was found.
            int topLevel = InvalidLevel;

            while (true)
            {
               auto searchResult = this->WeakSearch(key);

               if (searchResult.IsFound())
               {
                  nodeToBeDeleted = searchResult.GetNodeFound();
               }

               // A node gets physically linked from level 0 up to its top level.
               // Top level check ensures that we found the node at the level we were expecting it.
               // Due to the lock-free nature of weak-search, there is a race between predecessors being physically linked to the node and node being marked logically inserted.
               // It is possible for the weak search to snap predecessors in between the above points, then node gets marked as logically inserted and then the IsInserted below happening.
               if (!isLogicallyDeleted && (searchResult.IsFound() == false || nodeToBeDeleted->IsInserted == false || nodeToBeDeleted->TopLevel != searchResult.LevelFound || nodeToBeDeleted->IsDeleted))
               {
                  return false;
               }

               // If not already logically removed, lock it and mark it.
               if (!isLogicallyDeleted)
               {
                  topLevel = searchResult.LevelFound;
                  nodeToBeDeleted->Lock();
                  if (nodeToBeDeleted->IsDeleted)
                  {
                     nodeToBeDeleted->Unlock();
                     return false;
                  }

                  // Linearization point: IsDeleted is volatile.
                  nodeToBeDeleted->IsDeleted = true;
                  isLogicallyDeleted = true;
               }

               int highestLevelLocked = InvalidLevel;
               KFinally([&]()
               {
                  for (int level = highestLevelLocked; level >= 0; level--)
                  {
                     searchResult.GetPredecessor(level)->Unlock();
                  }
               });
               try
               {
                  bool isValid = true;
                  for (int level = 0; isValid && level <= topLevel; level++)
                  {
                     auto predecessor = searchResult.GetPredecessor(level);
                     predecessor->Lock();
                     highestLevelLocked = level;
                     isValid = predecessor->IsDeleted == false && predecessor->GetNextNode(level) == nodeToBeDeleted;
                  }

                  if (isValid == false)
                  {
                     std::this_thread::yield();
                     continue;
                  }

                  // To preserve the invariant that lower levels are super-set of higher levels, always unlink top to bottom.
                  // Memory Barrier could have been used to guarantee above but the node is already under lock
                  for (int level = topLevel; level >= 0; level--)
                  {
                     auto predecessor = searchResult.GetPredecessor(level);
                     auto newLink = nodeToBeDeleted->GetNextNode(level);

                     predecessor->SetNextNode(level, newLink);
                  }

                  // This requires that not between the nodeToBeDeleted.Lock and this throws.
                  nodeToBeDeleted->Unlock();

                  value = nodeToBeDeleted->Value;

#ifdef DBG
                  // This is an expensive assert that ensures that the node is physically removed from the skip list.
                  auto temp = this->WeakSearch(key);
                  ASSERT_IFNOT(temp.IsFound() == false, "Node not removed from skip list");
#endif

                  return true;
               }
               catch (...)
               {
                  throw;
               }
            }
         }

      public:
          void Add(/* [in] */ const TKey& key, /* [in] */ const TValue& value)
          {
              FastSkipListConcurrentApi();

              bool succeeded = TryAdd(key, value);
              ASSERT_IFNOT(succeeded, "Failed to add key and value. Key already exists");
          }

          bool Remove(/* [in] */ TKey const & key) override
          {
              FastSkipListSerialApi();

              TValue value;
              return TryRemove(key, value);
          }

          KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> GetEnumerator() const
          {
              KSharedPtr<FastSkipList<TKey, TValue>> skipList = const_cast<FastSkipList<TKey, TValue> *>(this);
              ktl::StatusCode status;
              KSharedPtr<IEnumerator<KeyValuePair<TKey, TValue>>> skiplistEnumerator;
              status = FastSkipList<TKey, TValue>::Enumerator::Create(skipList, skiplistEnumerator);
              if (!ktl::status::succeeded(status))
              {
                  return nullptr;
              }

              return skiplistEnumerator;
          }

          KSharedPtr<IFilterableEnumerator<TKey>> GetKeys() const
          {
              KSharedPtr<FastSkipList<TKey, TValue>> skipList = const_cast<FastSkipList<TKey, TValue> *>(this);
              ktl::StatusCode status;
              KSharedPtr<IFilterableEnumerator<TKey>> skiplistEnumerator;
              status = FastSkipList<TKey, TValue>::KeysEnumerator::Create(*skipList, skiplistEnumerator);
              if (!ktl::status::succeeded(status))
              {
                  return nullptr;
              }

              return skiplistEnumerator;
          }

      private:
         template <typename ValueFactory,
            typename NodeUpdateFunc>
            TValue GetOrAddOrUpdate(
               /* [in] */ TKey const & key,
               /* [in] */ ValueFactory valueFactory,
               /* [in] */ NodeUpdateFunc nodeUpdateFunc,
               /* [out][optional] */ bool * added = nullptr)
         {
            int insertLevel = this->GenerateLevel();

            while (true)
            {
               auto searchResult = WeakSearch(key);
               if (searchResult.IsFound())
               {
                  typename Node::SPtr nodeToBeUpdated = searchResult.GetNodeFound();
                  if (nodeToBeUpdated->IsDeleted)
                  {
                     continue;
                  }

                  // Spin until the duplicate key is logically inserted.
                  this->WaitUntilIsInserted(nodeToBeUpdated);

                  nodeToBeUpdated->Lock();

                  KFinally([&]()
                  {
                     nodeToBeUpdated->Unlock();
                  });
                  if (nodeToBeUpdated->IsDeleted)
                  {
                     continue;
                  }

                  nodeUpdateFunc(nodeToBeUpdated);
                  if (added)
                  {
                     *added = false;
                  }
                  return nodeToBeUpdated->Value;
               }

               int highestLevelLocked = InvalidLevel;
               KFinally([&]()
               {
                  // Unlock order is not important.
                  for (int level = highestLevelLocked; level >= 0; level--)
                  {
                     searchResult.GetPredecessor(level)->Unlock();
                  }
               });
               try
               {
                  bool isValid = true;
                  for (int level = 0; isValid && level <= insertLevel; level++)
                  {
                     auto predecessor = searchResult.GetPredecessor(level);
                     auto successor = searchResult.GetSuccessor(level);

                     predecessor->Lock();
                     highestLevelLocked = level;

                     // If predecessor is locked and the predecessor is still pointing at the successor, successor cannot be deleted.
                     isValid = this->IsValidLevel(predecessor, successor, level);
                  }

                  if (isValid == false)
                  {
                     continue;
                  }

                  // Create the new node and initialize all the next pointers.
                  TValue value = valueFactory(key);
                  typename Node::SPtr newNode = _new(CONCURRENTSKIPLIST_TAG, this->GetThisAllocator()) Node(key, value, insertLevel);
                  if (!newNode || !ktl::status::succeeded(newNode->Status()))
                  {
                     throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES);
                  }
                  for (int level = 0; level <= insertLevel; level++)
                  {
                     newNode->SetNextNode(level, searchResult.GetSuccessor(level));
                  }

                  // Ensure that the node is fully initialized before physical linking starts.
                  std::atomic_thread_fence(std::memory_order_seq_cst);

                  for (int level = 0; level <= insertLevel; level++)
                  {
                     // Remove takes a dependency of the fact that if found at expected level, all the predecessors have already been correctly linked.
                     // Hence we only need to use a MemoryBarrier before linking in the top level.
                     if (level == insertLevel)
                     {
                        std::atomic_thread_fence(std::memory_order_seq_cst);
                     }

                     searchResult.GetPredecessor(level)->SetNextNode(level, newNode);
                  }

                  // Linearization point: MemoryBarrier not required since IsInserted is a volatile member (hence implicitly uses MemoryBarrier).
                  newNode->IsInserted = true;
                  if (added)
                  {
                     *added = true;
                  }
                  return value;
               }
               catch (...)
               {
                  throw;
               }
            }
         }

         int GetCount(/* [in] */ int level)
         {
            int count = 0;
            typename Node::SPtr current = this->head_;
            while (true)
            {
               current = current->GetNextNode(level);

               ASSERT_IFNOT(current->Type != Node::Head, "Corrupted internal list");

               // If current is tail, this must be the end of the list.
               if (current->Type == Node::Tail)
               {
                  return count;
               }

               count++;
            }
         }

         void Verify()
         {
            // Verify the invariant that lower level lists are always super-set of higher-level lists.
            for (int i = BottomLevel; i < this->topLevel_; i++)
            {
               auto lowLevelCount = this->GetCount(i);
               auto highLevelCount = this->GetCount(i + 1);

               ASSERT_IFNOT(
                  lowLevelCount >= highLevelCount,
                  "Lower level lists should be superset of higher level lists - low level count: {0}, high level count: {1}",
                  lowLevelcount, highLevelCount);
            }
         }

         inline void WaitUntilIsInserted(/* [in] */ typename Node::SPtr const & node)
         {
            while (node->IsInserted == false)
            {
                std::this_thread::yield();
            }
         }

         inline int GenerateLevel()
         {
            int level = 0;
            while (level < this->topLevel_)
            {
               double divineChoice = randomGenerator_.NextDouble();
               if (divineChoice <= this->promotionProbability_)
               {
                  level++;
               }
               else
               {
                  break;
               }
            }

#ifdef DBG
            ASSERT_IFNOT(level > InvalidLevel && level <= this->topLevel_, "Invalid level: {0}", level);
#endif
            return level;

         }

         SearchResult WeakSearch(/* [in] */ TKey const & key) const
         {
            int levelFound = InvalidLevel;

            SearchResult result(numberOfLevels_);

            Node* predecessor = this->head_.RawPtr();
            for (int level = this->topLevel_; level >= 0; level--)
            {
               // TODO: Is MemoryBarrier required?
               Node* current = predecessor->GetNextNode1(level);

               while (true)
               {
                  int nodeComparison = this->Compare(current, key);
                  if (levelFound == InvalidLevel && nodeComparison == 0)
                  {
                     levelFound = level;
                  }

                  // current is >= searchKey, search at this level is over.
                  if (nodeComparison >= 0)
                  {
                     result.levels[level] = {predecessor, current};

                     break;
                  }

                  predecessor = current;
                  current = predecessor->GetNextNode1(level);
               }
            }

#ifdef DBG
            ASSERT_IFNOT(levelFound >= InvalidLevel && levelFound <= this->topLevel_, "Invalid level found: {0}", levelFound);
#endif
            result.LevelFound = levelFound;
            return result;
         }

         SearchResultForRead WeakSearchForRead(/* [in] */ TKey const & key) const
         {
            int levelFound = InvalidLevel;
            typename Node* predecessor = this->head_.RawPtr();
            typename Node* current = nullptr;
            for (int level = this->topLevel_; level >= 0; level--)
            {
               // TODO: Is MemoryBarrier required?
               current = predecessor->GetNextNode1(level);

               while (true)
               {
                  int nodeComparison = this->Compare(current, key);
                  if (levelFound == InvalidLevel && nodeComparison == 0)
                  {
                     levelFound = level;
                  }

                  // current is >= searchKey, search at this level is over.
                  if (nodeComparison >= 0)
                  {
                     break;
                  }

                  predecessor = current;
                  current = predecessor->GetNextNode1(level);
               }
            }

#ifdef DBG
            ASSERT_IFNOT(levelFound >= InvalidLevel && levelFound <= this->topLevel_, "Invalid level found: {0}", levelFound);
#endif
            return {levelFound != InvalidLevel, current};
         }

         int Compare(Node* const & node, TKey const & key) const
         {
            if (node->Type == Node::NodeType::Head)
            {
               return -1;
            }

            if (node->Type == Node::NodeType::Tail)
            {
               return 1;
            }

            return this->keyComparer_->Compare(node->Key, key);
         }

         int Compare(typename Node::SPtr const & node, TKey const & key) const
         {
            if (node->Type == Node::NodeType::Head)
            {
               return -1;
            }

            if (node->Type == Node::NodeType::Tail)
            {
               return 1;
            }

            return this->keyComparer_->Compare(node->Key, key);
         }

         bool IsValidLevel(typename Node::SPtr const & predecessor, typename Node::SPtr const & successor, int level)
         {
            ASSERT_IFNOT(predecessor != nullptr, "Predecessor is null");
            ASSERT_IFNOT(successor != nullptr, "Successor is null");

            return predecessor->IsDeleted == false && successor->IsDeleted == false && predecessor->GetNextNode(level) == successor;
         }

      private:
         class Node :
            public KObject<Node>,
            public KShared<Node>
         {
            K_FORCE_SHARED(Node)

         public:
            enum NodeType : unsigned char
            {
               Head = 0,
               Tail = 1,
               Data = 2
            };

            Node(/* [in] */ NodeType nodeType, /* [in] */ int height)
               : nextNodeArray_(new (std::nothrow) Link[height + 1]),
                 topLevel_(height),
                 nodeType_(nodeType),
               key_(),
               value_(),
               isInserted_(false),
               isDeleted_(false)
            {
               if (!nextNodeArray_) { this->SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES); }
            }

            Node(/* [in] */ TKey const & key, /* [in] */ TValue const & value, /* [in] */ int height)
               : nextNodeArray_(new (std::nothrow) Link[height + 1]),
                 topLevel_(height),
                 nodeType_(NodeType::Data),
               key_(key),
               value_(value),
               isInserted_(false),
               isDeleted_(false)
            {
               if (!nextNodeArray_) { this->SetConstructorStatus(STATUS_INSUFFICIENT_RESOURCES); }
            }

            __declspec(property(get = get_Key)) TKey const & Key;
            TKey const & get_Key() const
            {
               return key_;
            }

            __declspec(property(get = get_Value, put = put_Value)) TValue const & Value;
            TValue const & get_Value() const
            {
               return value_;
            }
            void put_Value(TValue const & val)
            {
               value_ = val;
            }

            __declspec(property(get = get_Type)) NodeType Type;
            NodeType get_Type() const
            {
               return nodeType_;
            }

            __declspec(property(get = get_IsInserted, put = put_IsInserted)) bool IsInserted;
            bool get_IsInserted() const
            {
               return isInserted_;
            }
            void put_IsInserted(bool val)
            {
               isInserted_ = val;
            }

            __declspec(property(get = get_IsDeleted, put = put_IsDeleted)) bool IsDeleted;
            bool get_IsDeleted() const
            {
               return isDeleted_;
            }
            void put_IsDeleted(bool val)
            {
               isDeleted_ = val;
            }

            __declspec(property(get = get_TopLevel)) int TopLevel;
            int get_TopLevel() const
            {
               return topLevel_;
            }

            SPtr GetNextNode(/* [in] */ int height) const
            {
               return nextNodeArray_[height];
            }

            Node* GetNextNode1(/* [in] */ int height) const
            {
               KSharedPtr<Node>& nextNode = nextNodeArray_[height];
               return nextNode.RawPtr();
            }

            void SetNextNode(/* [in] */ int height, /* [in] */ SPtr const & next)
            {
               nextNodeArray_[height] = next;
            }

            void Lock()
            {
               nodeLock_.lock();
            }

            void Unlock()
            {
               nodeLock_.unlock();
            }

         private:
            mutable std::recursive_mutex nodeLock_;
            using Link = typename Node::SPtr;
            std::unique_ptr<Link[]> nextNodeArray_;
            int const topLevel_;
            NodeType nodeType_;
            TKey key_;
            TValue value_;
            volatile bool isInserted_;
            volatile bool isDeleted_;
         };

         struct SearchResult
         {
            struct Level
            {
               Node* predecessor;
               Node* successor;
            };

            explicit SearchResult(int count) : levels(new (std::nothrow) Level[count])
            {
               if (!levels) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }
            }

            int LevelFound = InvalidLevel;
            std::unique_ptr<Level[]> levels;
            bool IsFound() const { return LevelFound != InvalidLevel; }
            Node* GetPredecessor(int level) const { return levels[level].predecessor; }
            Node* GetSuccessor(int level) const { return levels[level].successor; }
            Node* GetNodeFound() const
            {
               KInvariant(IsFound());
               return GetSuccessor(LevelFound);
            }
         };

         struct SearchResultForRead
         {
            bool IsFound;
            typename Node::SPtr SearchNode;
         };
      };

      template<typename TKey, typename TValue>
      FastSkipList<TKey, TValue>::~FastSkipList()
      {
      }
      template<typename TKey, typename TValue>
      FastSkipList<TKey, TValue>::Node::~Node()
      {
      }


   }
}
