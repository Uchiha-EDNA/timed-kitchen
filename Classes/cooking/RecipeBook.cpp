#include "cooking/RecipeBook.h"
#include "common/RecipeDefinitions.h"

#include <cstddef>
#include <vector>

namespace kitchen {
	namespace {
		//读取这道菜目前的状态，只有complete乐才返回recipeId
		DishResult makeDishResult(DishStatus status,
			const std::string& message, const std::string& recipeId = "") {
			DishResult result;
			result.status = status;
			result.message = message;

			if (status == DishStatus::Complete)
				result.recipeId = recipeId;

			return result;
		}

		//读取行为状态
		ActionResult  makeActionResult(bool success, Failure failure,
			const std::string& message) {
			ActionResult result;
			result.success = success;
			result.failure = failure;
			result.message = message;
			return result;
		}

		//将餐盘内容于一道配方进行比较,看餐盘中的状态是什么样
		DishStatus matchRecipe(const std::vector<Ingredient>& contents,
			const RecipeDefinition& recipe) {

			if (recipe.recipeId.empty() || recipe.ingredients.empty())
				return DishStatus::Invalid;

			std::vector<int> lack;//食材还缺什么及多少

			for (const IngredientRequest& requirement : recipe.ingredients) {
				if(requirement.count<=0||
					requirement.id == IngredientId::None||
					requirement.state == IngredientState::Burnt)
					return DishStatus::Invalid;

				lack.push_back(requirement.count);
			}

			for (const Ingredient& food : contents) {
				bool matched = false;

				for (std::size_t i = 0; i < recipe.ingredients.size(); ++i) {
					const IngredientRequest& requirement = recipe.ingredients[i];

					if (lack[i] > 0 &&
						food.id == requirement.id &&
						food.state == requirement.state) {
						--lack[i];
						matched = true;
						break;
					}
				}

				if (!matched && !recipe.allowExtraIngredients) {
					return DishStatus::Invalid;
				}
			}

			for (int count : lack) {
				if (count > 0) {
					return DishStatus::Incomplete;
				}
			}

			return DishStatus::Complete;
		}

		//仅对已经通过配方校验的条目调用
		std::size_t requiredCount(const RecipeDefinition& recipe) {
			std::size_t count = 0;

			for (const IngredientRequest& requirement : recipe.ingredients) {
				count += static_cast<std::size_t>(requirement.count);
			}

			return count;
		}
	}//namespace

	//
	DishResult RecipeBook::inspect(const Item& item) const {
		//检测是否是盘子，是盘子才能继续
		if (item.kind != ItemKind::Plate) {
			return makeDishResult(DishStatus::Invalid, "该物件不是碟子");
		}

		//判断是否是脏盘子
		if (item.dirtyPlate) {
			return makeDishResult(DishStatus::Invalid, "这是脏碟子，需要清洗");
		}

		//判断是否是空盘子
		if (item.contents.empty()) {
			return makeDishResult(DishStatus::EmptyPlate, "这是空盘");
		}

		//判断食物中的食材是否符合条件
		for (const Ingredient& food : item.contents) {

			if (food.id == IngredientId::None) {
				return makeDishResult(DishStatus::Invalid, "餐盘中存在无效食材");
			}

			if (food.state == IngredientState::Burnt) {
				return makeDishResult(DishStatus::Invalid, "餐盘中存在烧焦食材");
			}
		}

		const RecipeDefinition* bestRecipe = nullptr;
		std::size_t bestCount = 0;
		bool incomplete = false;

		//多道菜同时匹配时，优先需求更多的菜，同数量时优先不允许额外食材的配方
		for (const RecipeDefinition& recipe : getRecipeDefinition()) {
			const DishStatus status = matchRecipe(item.contents, recipe);

			if (status == DishStatus::Complete) {
				const std::size_t count = requiredCount(recipe);
				if (!bestRecipe || count > bestCount ||
					(count == bestCount && bestRecipe->allowExtraIngredients &&
						!recipe.allowExtraIngredients)) {
					bestRecipe = &recipe;
					bestCount = count;
				}
			}
			else if (status == DishStatus::Incomplete) {
				incomplete = true;
			}
		}

		if (bestRecipe) {
			return makeDishResult(DishStatus::Complete, 
				"已完成"+ bestRecipe->displayName,bestRecipe->recipeId);
		}

		if (incomplete) {
			return makeDishResult(DishStatus::Incomplete,
				"菜品尚未完成，还缺少食材");
		}

		return makeDishResult(DishStatus::Invalid,
			"食材种类、加工状态或数量不符合菜谱");
	}

	//检查是否为餐盘、是否已满、食材是否允许装盘；只校验，不修改数据
	ActionResult RecipeBook::canAddToPlate(const Item& plate,
		const Ingredient& ingredient) const {
		//判断是否为盘子
		if (plate.kind != ItemKind::Plate) {
			return makeActionResult(false, Failure::WrongItem, "目标物品不是餐盘");
		}

		//判断是否是脏盘子
		if (plate.dirtyPlate) {
			return makeActionResult(false, Failure::WrongItem, "脏盘需要清洗");
		}

		//判断食材有效否
		if (ingredient.id == IngredientId::None) {
			return makeActionResult(false, Failure::WrongItem, "无效食材");
		}

		//判断烧焦食物不能装盘
		if (ingredient.state == IngredientState::Burnt) {
			return makeActionResult(false, Failure::WrongItem, "烧焦食材不能装盘");
		}

		//在副本中添加，保证本函数不会修改原餐盘（const）
		Item candidate = plate;
		candidate.contents.push_back(ingredient);

		const DishResult dish = inspect(candidate);

		//添加之后，必须仍是一道完整菜或某道菜的合法未完成组合。
		if (dish.status != DishStatus::Complete &&
			dish.status != DishStatus::Incomplete) {
			return makeActionResult(false,Failure::InvalidDish,dish.message);
		}

		return makeActionResult(true, Failure::None, "可以加入餐盘");
	}
} //namespace kitchen